/*
 * Copyright (C) 2011-2022 FlylinkDC++ Team https://www.fly-server.ru
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */

#ifndef DCPLUSPLUS_FLY_THEME_CONTROLS_H
#define DCPLUSPLUS_FLY_THEME_CONTROLS_H

#pragma once

#include <windows.h>
#include <commctrl.h>

#include "Colors.h"

// The helpers that paint the parts of the UI that are drawn by the common
// controls. The dark mode of the OS (see Colors.h) does not affect them on
// Windows 10 when the system theme is light: the command bar, the headers of
// the lists and the buttons stay light and their text stays black. The helpers
// below either switch the control to the classic (unthemed) drawing and set
// the colors explicitly or paint the control themselves.
namespace FlyTheme
{
	inline COLORREF getChromeBgColor()
	{
		return getDialogBgColor();
	}

	inline COLORREF getChromeTextColor()
	{
		return getDialogTextColor();
	}

	inline COLORREF getChromeBorderColor()
	{
		return SettingsManager::isDarkTheme() ? RGB(70, 72, 76) : ::GetSysColor(COLOR_BTNSHADOW);
	}

	inline COLORREF getChromeHoverColor()
	{
		return SettingsManager::isDarkTheme() ? RGB(60, 62, 66) : ::GetSysColor(COLOR_HIGHLIGHT);
	}

	inline COLORREF getChromePressedColor()
	{
		return SettingsManager::isDarkTheme() ? RGB(78, 80, 84) : ::GetSysColor(COLOR_3DSHADOW);
	}

	inline COLORREF getDisabledTextColor()
	{
		return SettingsManager::isDarkTheme() ? RGB(130, 132, 136) : ::GetSysColor(COLOR_GRAYTEXT);
	}

	inline bool isRichEditClass(const wchar_t* p_class)
	{
		return wcscmp(p_class, L"RichEdit20W") == 0 || wcscmp(p_class, L"RichEdit50W") == 0 ||
		       wcscmp(p_class, L"RICHEDIT20W") == 0 || wcscmp(p_class, L"RICHEDIT50W") == 0 ||
		       wcscmp(p_class, L"RichEdit") == 0 || wcscmp(p_class, L"RICHEDIT") == 0;
	}

	inline void paintDarkHeader(HWND p_hWnd)
	{
		PAINTSTRUCT l_ps = { 0 };
		HDC l_dc = ::BeginPaint(p_hWnd, &l_ps);
		RECT l_client = { 0 };
		::GetClientRect(p_hWnd, &l_client);
		const HBRUSH l_bg = getDialogBrush();
		::FillRect(l_dc, &l_client, l_bg);

		const HFONT l_font = reinterpret_cast<HFONT>(::SendMessage(p_hWnd, WM_GETFONT, 0, 0));
		const HGDIOBJ l_oldFont = l_font ? ::SelectObject(l_dc, l_font) : nullptr;
		::SetBkMode(l_dc, TRANSPARENT);

		const int l_count = Header_GetItemCount(p_hWnd);
		for (int i = 0; i < l_count; ++i)
		{
			RECT l_item = { 0 };
			if (!Header_GetItemRect(p_hWnd, i, &l_item))
			{
				continue;
			}
			::FillRect(l_dc, &l_item, l_bg);

			RECT l_separator = l_item;
			l_separator.left = l_separator.right - 1;
			const HBRUSH l_border = ::CreateSolidBrush(getChromeBorderColor());
			::FillRect(l_dc, &l_separator, l_border);
			::DeleteObject(l_border);

			wchar_t l_text[512] = { 0 };
			HDITEM l_itemInfo = { 0 };
			l_itemInfo.mask = HDI_TEXT | HDI_FORMAT;
			l_itemInfo.pszText = l_text;
			l_itemInfo.cchTextMax = _countof(l_text);
			if (!Header_GetItem(p_hWnd, i, &l_itemInfo))
			{
				continue;
			}

			const bool l_hasArrow = (l_itemInfo.fmt & (HDF_SORTUP | HDF_SORTDOWN)) != 0;
			RECT l_textRect = l_item;
			l_textRect.left += 6;
			l_textRect.right -= l_hasArrow ? 18 : 6;
			::SetTextColor(l_dc, getChromeTextColor());
			UINT l_format = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
			if (l_itemInfo.fmt & HDF_CENTER)
			{
				l_format |= DT_CENTER;
			}
			else if (l_itemInfo.fmt & HDF_RIGHT)
			{
				l_format |= DT_RIGHT;
			}
			::DrawTextW(l_dc, l_text, -1, &l_textRect, l_format);

			if (l_hasArrow)
			{
				const int l_cx = l_item.right - 10;
				const int l_cy = (l_item.top + l_item.bottom) / 2;
				POINT l_points[3];
				if (l_itemInfo.fmt & HDF_SORTUP)
				{
					l_points[0].x = l_cx - 4; l_points[0].y = l_cy + 2;
					l_points[1].x = l_cx + 4; l_points[1].y = l_cy + 2;
					l_points[2].x = l_cx;     l_points[2].y = l_cy - 3;
				}
				else
				{
					l_points[0].x = l_cx - 4; l_points[0].y = l_cy - 2;
					l_points[1].x = l_cx + 4; l_points[1].y = l_cy - 2;
					l_points[2].x = l_cx;     l_points[2].y = l_cy + 3;
				}
				const HBRUSH l_arrow = ::CreateSolidBrush(getChromeTextColor());
				const HGDIOBJ l_oldBrush = ::SelectObject(l_dc, l_arrow);
				::Polygon(l_dc, l_points, 3);
				::SelectObject(l_dc, l_oldBrush);
				::DeleteObject(l_arrow);
			}
		}

		if (l_oldFont)
		{
			::SelectObject(l_dc, l_oldFont);
		}
		::EndPaint(p_hWnd, &l_ps);
	}

	inline LRESULT CALLBACK darkHeaderSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                               UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkHeaderSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			return 1;
		}
		if (p_uMsg == WM_PAINT)
		{
			paintDarkHeader(p_hWnd);
			return 0;
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkHeader(HWND p_hWnd)
	{
		::SetWindowSubclass(p_hWnd, darkHeaderSubclassProc, 1, 0);
	}

	inline void paintDarkButton(HWND p_hWnd)
	{
		PAINTSTRUCT l_ps = { 0 };
		HDC l_dc = ::BeginPaint(p_hWnd, &l_ps);
		RECT l_client = { 0 };
		::GetClientRect(p_hWnd, &l_client);

		const LONG l_style = ::GetWindowLong(p_hWnd, GWL_STYLE);
		const bool l_disabled = !::IsWindowEnabled(p_hWnd);
		const bool l_pushed = (::SendMessage(p_hWnd, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
		const bool l_default = (l_style & BS_TYPEMASK) == BS_DEFPUSHBUTTON;

		const HBRUSH l_bg = ::CreateSolidBrush(l_pushed ? getChromePressedColor() : getChromeBgColor());
		::FillRect(l_dc, &l_client, l_bg);
		::DeleteObject(l_bg);

		const HBRUSH l_border = ::CreateSolidBrush(l_default ? RGB(0, 120, 215) : getChromeBorderColor());
		::FrameRect(l_dc, &l_client, l_border);
		::DeleteObject(l_border);

		const HFONT l_font = reinterpret_cast<HFONT>(::SendMessage(p_hWnd, WM_GETFONT, 0, 0));
		const HGDIOBJ l_oldFont = l_font ? ::SelectObject(l_dc, l_font) : nullptr;
		::SetBkMode(l_dc, TRANSPARENT);
		::SetTextColor(l_dc, l_disabled ? getDisabledTextColor() : getChromeTextColor());

		wchar_t l_text[512] = { 0 };
		::GetWindowText(p_hWnd, l_text, _countof(l_text));
		RECT l_textRect = l_client;
		::DrawTextW(l_dc, l_text, -1, &l_textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

		if (::GetFocus() == p_hWnd)
		{
			RECT l_focus = l_client;
			::InflateRect(&l_focus, -4, -4);
			::DrawFocusRect(l_dc, &l_focus);
		}

		if (l_oldFont)
		{
			::SelectObject(l_dc, l_oldFont);
		}
		::EndPaint(p_hWnd, &l_ps);
	}

	inline LRESULT CALLBACK darkButtonSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                               UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkButtonSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			return 1;
		}
		if (p_uMsg == WM_PAINT)
		{
			paintDarkButton(p_hWnd);
			return 0;
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkButton(HWND p_hWnd)
	{
		::SetWindowSubclass(p_hWnd, darkButtonSubclassProc, 1, 0);
	}

	// The combo box forwards the WM_CTLCOLOR* messages of its edit part and
	// of the drop-down list to its parent window. The toolbar that contains
	// the quick search box does not handle them, so the combo box is
	// subclassed to paint the edit part and the list with the dark colors.
	inline LRESULT CALLBACK darkComboSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                              UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkComboSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_CTLCOLOREDIT || p_uMsg == WM_CTLCOLORLISTBOX || p_uMsg == WM_CTLCOLORSTATIC)
		{
			return handleCtlColor(p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			RECT l_client = { 0 };
			::GetClientRect(p_hWnd, &l_client);
			::FillRect(reinterpret_cast<HDC>(p_wParam), &l_client, getDialogBrush());
			return 1;
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkCombo(HWND p_hWnd)
	{
		::SetWindowSubclass(p_hWnd, darkComboSubclassProc, 1, 0);
	}

	// The status bar of a chat frame is painted by the OS with the light
	// system colors even when the dark theme is active. The bar has no child
	// controls, so it is painted completely here.
	inline void paintDarkStatusBar(HWND p_hWnd)
	{
		PAINTSTRUCT l_ps = { 0 };
		HDC l_dc = ::BeginPaint(p_hWnd, &l_ps);
		RECT l_client = { 0 };
		::GetClientRect(p_hWnd, &l_client);

		::FillRect(l_dc, &l_client, getDialogBrush());
		::SetBkMode(l_dc, TRANSPARENT);
		::SetTextColor(l_dc, getDialogTextColor());
		const HFONT l_font = reinterpret_cast<HFONT>(::SendMessage(p_hWnd, WM_GETFONT, 0, 0));
		const HGDIOBJ l_oldFont = l_font ? ::SelectObject(l_dc, l_font) : nullptr;

		const int l_parts = static_cast<int>(::SendMessage(p_hWnd, SB_GETPARTS, 0, 0));
		if (l_parts <= 1)
		{
			wchar_t l_text[512] = { 0 };
			::SendMessage(p_hWnd, SB_GETTEXT, 0, reinterpret_cast<LPARAM>(l_text));
			RECT l_textRect = l_client;
			l_textRect.left += 2;
			l_textRect.right -= 2;
			::DrawTextW(l_dc, l_text, -1, &l_textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		}
		else
		{
			for (int i = 0; i < l_parts; ++i)
			{
				RECT l_part = { 0 };
				if (!::SendMessage(p_hWnd, SB_GETRECT, i, reinterpret_cast<LPARAM>(&l_part)))
				{
					continue;
				}
				wchar_t l_text[512] = { 0 };
				::SendMessage(p_hWnd, SB_GETTEXT, i, reinterpret_cast<LPARAM>(l_text));
				l_part.left += 2;
				l_part.right -= 2;
				::DrawTextW(l_dc, l_text, -1, &l_part, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			}
		}

		if (l_oldFont)
		{
			::SelectObject(l_dc, l_oldFont);
		}
		::EndPaint(p_hWnd, &l_ps);
	}

	inline LRESULT CALLBACK darkStatusBarSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                                  UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkStatusBarSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			return 1;
		}
		if (p_uMsg == WM_PAINT)
		{
			paintDarkStatusBar(p_hWnd);
			return 0;
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkStatusBar(HWND p_hWnd)
	{
		setWindowTheme(p_hWnd, L"");
		::SetWindowSubclass(p_hWnd, darkStatusBarSubclassProc, 1, 0);
		::InvalidateRect(p_hWnd, nullptr, TRUE);
	}

	// The command bar of WTL (the menu bar) and the toolbars paint their
	// background with the system colors and draw the buttons with the theme of
	// the toolbar. The controls are painted here because the OS keeps the light
	// system colors when the system theme is light.
	inline void paintDarkToolbar(HWND p_hWnd)
	{
		PAINTSTRUCT l_ps = { 0 };
		HDC l_dc = ::BeginPaint(p_hWnd, &l_ps);
		RECT l_client = { 0 };
		::GetClientRect(p_hWnd, &l_client);

		const HBRUSH l_bg = ::CreateSolidBrush(getChromeBgColor());
		::FillRect(l_dc, &l_client, l_bg);
		::DeleteObject(l_bg);

		const HFONT l_font = reinterpret_cast<HFONT>(::SendMessage(p_hWnd, WM_GETFONT, 0, 0));
		const HGDIOBJ l_oldFont = ::SelectObject(l_dc, l_font ? l_font : ::GetStockObject(DEFAULT_GUI_FONT));
		::SetBkMode(l_dc, TRANSPARENT);

		const HIMAGELIST l_images = reinterpret_cast<HIMAGELIST>(::SendMessage(p_hWnd, TB_GETIMAGELIST, 0, 0));
		const HIMAGELIST l_hotImages = reinterpret_cast<HIMAGELIST>(::SendMessage(p_hWnd, TB_GETHOTIMAGELIST, 0, 0));
		const HIMAGELIST l_disabledImages = reinterpret_cast<HIMAGELIST>(::SendMessage(p_hWnd, TB_GETDISABLEDIMAGELIST, 0, 0));
		int l_imageWidth = 0;
		int l_imageHeight = 0;
		if (l_images)
		{
			ImageList_GetIconSize(l_images, &l_imageWidth, &l_imageHeight);
		}

		const int l_hot = static_cast<int>(::SendMessage(p_hWnd, TB_GETHOTITEM, 0, 0));
		const int l_count = static_cast<int>(::SendMessage(p_hWnd, TB_BUTTONCOUNT, 0, 0));
		for (int i = 0; i < l_count; ++i)
		{
			TBBUTTON l_button = { 0 };
			RECT l_item = { 0 };
			if (!::SendMessage(p_hWnd, TB_GETBUTTON, i, reinterpret_cast<LPARAM>(&l_button)) ||
			        !::SendMessage(p_hWnd, TB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&l_item)))
			{
				continue;
			}

			if (l_button.fsStyle & TBSTYLE_SEP)
			{
				const int l_x = (l_item.left + l_item.right) / 2;
				const HBRUSH l_separator = ::CreateSolidBrush(getChromeBorderColor());
				RECT l_line = { l_x, l_item.top + 4, l_x + 1, l_item.bottom - 4 };
				::FillRect(l_dc, &l_line, l_separator);
				::DeleteObject(l_separator);
				continue;
			}

			const bool l_disabled = (l_button.fsState & TBSTATE_ENABLED) == 0;
			const bool l_pressed = (l_button.fsState & TBSTATE_PRESSED) != 0;
			const bool l_checked = (l_button.fsState & TBSTATE_CHECKED) != 0;
			if (i == l_hot || l_pressed || l_checked)
			{
				const HBRUSH l_hover = ::CreateSolidBrush(l_pressed ? getChromePressedColor() : getChromeHoverColor());
				::FillRect(l_dc, &l_item, l_hover);
				::DeleteObject(l_hover);
			}

			const bool l_hasImage = l_button.iBitmap >= 0 && l_images != nullptr;
			if (l_hasImage)
			{
				HIMAGELIST l_drawImages = l_images;
				if (l_disabled && l_disabledImages)
				{
					l_drawImages = l_disabledImages;
				}
				else if (i == l_hot && l_hotImages)
				{
					l_drawImages = l_hotImages;
				}
				const int l_x = l_item.left + (l_item.right - l_item.left - l_imageWidth) / 2;
				const int l_y = l_item.top + (l_item.bottom - l_item.top - l_imageHeight) / 2;
				ImageList_Draw(l_drawImages, l_button.iBitmap, l_dc, l_x, l_y, ILD_TRANSPARENT);
			}

			wchar_t l_text[512] = { 0 };
			if (::SendMessage(p_hWnd, TB_GETBUTTONTEXT, l_button.idCommand,
			                  reinterpret_cast<LPARAM>(l_text)) > 0)
			{
				::SetTextColor(l_dc, l_disabled ? getDisabledTextColor() : getChromeTextColor());
				RECT l_textRect = l_item;
				UINT l_format = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
				if (l_hasImage)
				{
					l_textRect.left += l_imageWidth + 4;
					l_format |= DT_LEFT;
				}
				else
				{
					l_format |= DT_CENTER;
				}
				::DrawTextW(l_dc, l_text, -1, &l_textRect, l_format);
			}
		}

		::SelectObject(l_dc, l_oldFont);
		::EndPaint(p_hWnd, &l_ps);
	}

	inline LRESULT CALLBACK darkToolbarSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                                UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkToolbarSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			return 1;
		}
		if (p_uMsg == WM_PAINT)
		{
			paintDarkToolbar(p_hWnd);
			return 0;
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkToolbar(HWND p_hWnd)
	{
		::SetWindowSubclass(p_hWnd, darkToolbarSubclassProc, 1, 0);
	}

	// The toolbars are children of the rebar and the notifications of the
	// toolbars are sent to the rebar. The rebar is subclassed to paint the text
	// of the toolbar buttons with the light color.
	inline LRESULT CALLBACK darkReBarSubclassProc(HWND p_hWnd, UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam,
	                                              UINT_PTR p_uIdSubclass, DWORD_PTR /*p_dwRefData*/)
	{
		if (p_uMsg == WM_NCDESTROY)
		{
			::RemoveWindowSubclass(p_hWnd, darkReBarSubclassProc, p_uIdSubclass);
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (!SettingsManager::isDarkTheme())
		{
			return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
		}
		if (p_uMsg == WM_ERASEBKGND)
		{
			RECT l_client = { 0 };
			::GetClientRect(p_hWnd, &l_client);
			const HBRUSH l_bg = ::CreateSolidBrush(getChromeBgColor());
			::FillRect(reinterpret_cast<HDC>(p_wParam), &l_client, l_bg);
			::DeleteObject(l_bg);
			return 1;
		}
		if (p_uMsg == WM_NOTIFY)
		{
			LPNMHDR l_header = reinterpret_cast<LPNMHDR>(p_lParam);
			if (l_header && l_header->code == NM_CUSTOMDRAW)
			{
				wchar_t l_class[64] = { 0 };
				if (!::GetClassName(l_header->hwndFrom, l_class, _countof(l_class)))
				{
					return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
				}
				if (wcscmp(l_class, L"ToolbarWindow32") == 0 || wcscmp(l_class, L"WTL_MDICommandBar") == 0 ||
				        wcscmp(l_class, L"WTL_CommandBar") == 0)
				{
					LPNMTBCUSTOMDRAW l_customDraw = reinterpret_cast<LPNMTBCUSTOMDRAW>(l_header);
					const bool l_commandBar = wcscmp(l_class, L"WTL_MDICommandBar") == 0 ||
					                          wcscmp(l_class, L"WTL_CommandBar") == 0;
					if (l_customDraw->nmcd.dwDrawStage == CDDS_PREPAINT)
					{
						const HBRUSH l_bg = ::CreateSolidBrush(getChromeBgColor());
						::FillRect(l_customDraw->nmcd.hdc, &l_customDraw->nmcd.rc, l_bg);
						::DeleteObject(l_bg);
						return CDRF_NOTIFYITEMDRAW;
					}
					if (l_customDraw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
					{
						const bool l_disabled = (l_customDraw->nmcd.uItemState & CDIS_DISABLED) != 0;
						const bool l_hot = (l_customDraw->nmcd.uItemState & (CDIS_HOT | CDIS_SELECTED)) != 0;
						const HBRUSH l_bg = ::CreateSolidBrush(l_hot ? getChromeHoverColor() : getChromeBgColor());
						::FillRect(l_customDraw->nmcd.hdc, &l_customDraw->nmcd.rc, l_bg);
						::DeleteObject(l_bg);
						if (l_commandBar)
						{
							wchar_t l_text[512] = { 0 };
							if (::SendMessage(l_header->hwndFrom, TB_GETBUTTONTEXT, l_customDraw->nmcd.dwItemSpec,
							                  reinterpret_cast<LPARAM>(l_text)) > 0)
							{
								const HFONT l_font = reinterpret_cast<HFONT>(::SendMessage(l_header->hwndFrom, WM_GETFONT, 0, 0));
								const HGDIOBJ l_oldFont = l_font ? ::SelectObject(l_customDraw->nmcd.hdc, l_font) : nullptr;
								::SetBkMode(l_customDraw->nmcd.hdc, TRANSPARENT);
								::SetTextColor(l_customDraw->nmcd.hdc, l_disabled ? getDisabledTextColor() : getChromeTextColor());
								RECT l_textRect = l_customDraw->nmcd.rc;
								::DrawTextW(l_customDraw->nmcd.hdc, l_text, -1, &l_textRect,
								            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
								if (l_oldFont)
								{
									::SelectObject(l_customDraw->nmcd.hdc, l_oldFont);
								}
							}
							return CDRF_SKIPDEFAULT;
						}
						l_customDraw->clrText = l_disabled ? getDisabledTextColor() : getChromeTextColor();
						l_customDraw->nStringBkMode = TRANSPARENT;
						return CDRF_NEWFONT;
					}
				}
			}
		}
		return ::DefSubclassProc(p_hWnd, p_uMsg, p_wParam, p_lParam);
	}

	inline void subclassDarkReBar(HWND p_hWnd)
	{
		::SetWindowSubclass(p_hWnd, darkReBarSubclassProc, 1, 0);
	}

	// The common controls that are painted by the OS with the light system
	// colors are switched to the classic (unthemed) drawing. The background and
	// the text colors of the classic controls are set by the WM_CTLCOLOR*
	// handlers of the dialogs (see FlyThemeDlg.h and PropPage.cpp).
	inline void prepareControlForDarkMode(HWND p_hWnd, bool p_dark)
	{
		wchar_t l_class[64] = { 0 };
		if (!::GetClassName(p_hWnd, l_class, _countof(l_class)))
		{
			return;
		}

		if (wcscmp(l_class, L"SysTreeView32") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			::SendMessage(p_hWnd, TVM_SETBKCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getDialogBgColor()) : static_cast<LPARAM>(::GetSysColor(COLOR_WINDOW)));
			::SendMessage(p_hWnd, TVM_SETTEXTCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getDialogTextColor()) : static_cast<LPARAM>(::GetSysColor(COLOR_WINDOWTEXT)));
			return;
		}

		if (wcscmp(l_class, L"Edit") == 0 || wcscmp(l_class, L"ListBox") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			return;
		}

		if (wcscmp(l_class, L"ComboBox") == 0 || wcscmp(l_class, L"ComboBoxEx32") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			if (p_dark)
			{
				subclassDarkCombo(p_hWnd);
			}
			return;
		}

		if (wcscmp(l_class, L"Button") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			const LONG l_style = ::GetWindowLong(p_hWnd, GWL_STYLE);
			const LONG l_type = l_style & BS_TYPEMASK;
			// a button with an icon or a bitmap is painted by the OS: the
			// custom drawing of the text would hide the image
			if ((l_type == BS_PUSHBUTTON || l_type == BS_DEFPUSHBUTTON) &&
			        (l_style & (BS_BITMAP | BS_ICON)) == 0)
			{
				subclassDarkButton(p_hWnd);
			}
			return;
		}

		if (wcscmp(l_class, L"SysListView32") == 0)
		{
			if (p_dark)
			{
				const HWND l_header = reinterpret_cast<HWND>(::SendMessage(p_hWnd, LVM_GETHEADER, 0, 0));
				if (l_header)
				{
					subclassDarkHeader(l_header);
				}
			}
			return;
		}

		if (wcscmp(l_class, L"SysHeader32") == 0)
		{
			if (p_dark)
			{
				subclassDarkHeader(p_hWnd);
			}
			return;
		}

		if (wcscmp(l_class, L"ToolbarWindow32") == 0 || wcscmp(l_class, L"WTL_MDICommandBar") == 0 ||
		        wcscmp(l_class, L"WTL_CommandBar") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			::SendMessage(p_hWnd, CCM_SETBKCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getChromeBgColor()) : static_cast<LPARAM>(CLR_DEFAULT));
			if (p_dark)
			{
				subclassDarkToolbar(p_hWnd);
			}
			return;
		}

		if (wcscmp(l_class, L"ReBarWindow32") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			::SendMessage(p_hWnd, RB_SETBKCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getChromeBgColor()) : static_cast<LPARAM>(CLR_DEFAULT));
			subclassDarkReBar(p_hWnd);
			return;
		}

		if (wcscmp(l_class, L"msctls_statusbar32") == 0)
		{
			setWindowTheme(p_hWnd, p_dark ? L"" : nullptr);
			if (p_dark)
			{
				subclassDarkStatusBar(p_hWnd);
			}
			return;
		}

		if (wcscmp(l_class, L"tooltips_class32") == 0)
		{
			::SendMessage(p_hWnd, TTM_SETTIPBKCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getDialogBgColor()) : static_cast<LPARAM>(::GetSysColor(COLOR_INFOBK)));
			::SendMessage(p_hWnd, TTM_SETTIPTEXTCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getDialogTextColor()) : static_cast<LPARAM>(::GetSysColor(COLOR_INFOTEXT)));
			return;
		}

		if (isRichEditClass(l_class))
		{
			::SendMessage(p_hWnd, EM_SETBKGNDCOLOR, 0,
			              p_dark ? static_cast<LPARAM>(getDialogBgColor()) : static_cast<LPARAM>(::GetSysColor(COLOR_WINDOW)));
			return;
		}
	}

	// Applies the dark mode of the OS to the window and to all its children.
	inline void applyDarkModeToWindow(HWND p_hWnd, bool p_dark)
	{
		if (!p_hWnd)
		{
			return;
		}
		wchar_t l_class[64] = { 0 };
		if (::GetClassName(p_hWnd, l_class, _countof(l_class)))
		{
			allowDarkModeForWindow(p_hWnd, p_dark);
			if (isDarkThemeWindowClass(l_class))
			{
				setWindowTheme(p_hWnd, p_dark ? L"DarkMode_Explorer" : nullptr);
			}
			prepareControlForDarkMode(p_hWnd, p_dark);
		}
		for (HWND l_child = ::GetWindow(p_hWnd, GW_CHILD); l_child; l_child = ::GetWindow(l_child, GW_HWNDNEXT))
		{
			applyDarkModeToWindow(l_child, p_dark);
		}
	}
}

#endif // DCPLUSPLUS_FLY_THEME_CONTROLS_H
