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

#ifndef DCPLUSPLUS_FLY_THEME_DLG_H
#define DCPLUSPLUS_FLY_THEME_DLG_H

#pragma once

#include <atlbase.h>
#include <atlwin.h>

#include "FlyThemeControls.h"

// The mixin that paints a dialog and its controls with the dark theme of the
// application. The dialog background becomes dark and the text of the controls
// becomes light - without it the text of the dialogs is painted with the
// system color COLOR_WINDOWTEXT (black) and it is not readable on the dark
// background. The dark mode of the OS is also applied to the controls of the
// dialog (buttons, lists, scrollbars) when the dialog is created.
//
// Usage: add the base class and the CHAIN_MSG_MAP to the dialog:
//
//   class MyDlg : public CDialogImpl<MyDlg>, public CFlyThemeDlg
//   {
//       BEGIN_MSG_MAP(MyDlg)
//           CHAIN_MSG_MAP(CFlyThemeDlg)
//           ...
//       END_MSG_MAP()
//   };
//
// The chain must be the first entry of the message map: the WM_CTLCOLOR*
// messages must be handled before the handlers of the dialog itself.
class CFlyThemeDlg
{
	public:
		CFlyThemeDlg() : m_hThemeWnd(nullptr), m_themeAppliedDark(false), m_themeInitialized(false) { }

		void setThemeWindow(HWND p_hWnd)
		{
			m_hThemeWnd = p_hWnd;
		}

		LRESULT onInitDialog(UINT /*p_uMsg*/, WPARAM p_wParam, LPARAM /*p_lParam*/, BOOL& p_bHandled)
		{
			// WM_INITDIALOG is sent after all the controls of the dialog are
			// created: the dark mode of the OS can be applied to the whole
			// dialog here, before it is painted for the first time. wParam is
			// the control that receives the focus (not the dialog itself), so
			// the parent of the control is used.
			const HWND l_control = reinterpret_cast<HWND>(p_wParam);
			if (l_control)
			{
				const HWND l_parent = ::GetParent(l_control);
				applyThemeIfNeeded(l_parent ? l_parent : l_control);
			}
			p_bHandled = FALSE;
			return 0;
		}

		void applyThemeIfNeeded(HWND p_hWnd)
		{
			if (!p_hWnd || !::IsWindow(p_hWnd))
			{
				return;
			}
			if (!m_hThemeWnd)
			{
				m_hThemeWnd = p_hWnd;
			}
			const bool l_dark = SettingsManager::isDarkTheme();
			if (m_themeInitialized && m_themeAppliedDark == l_dark)
			{
				return;
			}
			FlyTheme::applyDarkTitleBar(m_hThemeWnd, l_dark);
			FlyTheme::applyDarkModeToWindow(m_hThemeWnd, l_dark);
			m_themeAppliedDark = l_dark;
			m_themeInitialized = true;
			::RedrawWindow(m_hThemeWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
		}

		HWND getDialogHwnd(UINT p_uMsg, LPARAM p_lParam)
		{
			if (p_uMsg == WM_CTLCOLORDLG)
			{
				return reinterpret_cast<HWND>(p_lParam);
			}
			const HWND l_control = reinterpret_cast<HWND>(p_lParam);
			if (!l_control)
			{
				return m_hThemeWnd;
			}
			const HWND l_parent = ::GetParent(l_control);
			return l_parent ? l_parent : l_control;
		}

		LRESULT onShowWindow(UINT /*p_uMsg*/, WPARAM p_wParam, LPARAM /*p_lParam*/, BOOL& p_bHandled)
		{
			p_bHandled = FALSE;
			if (p_wParam && m_hThemeWnd)
			{
				applyThemeIfNeeded(m_hThemeWnd);
			}
			return 0;
		}

		LRESULT onActivate(UINT /*p_uMsg*/, WPARAM p_wParam, LPARAM /*p_lParam*/, BOOL& p_bHandled)
		{
			p_bHandled = FALSE;
			if (LOWORD(p_wParam) != WA_INACTIVE && m_hThemeWnd)
			{
				applyThemeIfNeeded(m_hThemeWnd);
			}
			return 0;
		}

		LRESULT onThemeChanged(UINT /*p_uMsg*/, WPARAM /*p_wParam*/, LPARAM /*p_lParam*/, BOOL& p_bHandled)
		{
			p_bHandled = FALSE;
			if (m_hThemeWnd)
			{
				m_themeInitialized = false;
				applyThemeIfNeeded(m_hThemeWnd);
			}
			return 0;
		}

		LRESULT onCtlColor(UINT p_uMsg, WPARAM p_wParam, LPARAM p_lParam, BOOL& p_bHandled)
		{
			if (!SettingsManager::isDarkTheme())
			{
				applyThemeIfNeeded(getDialogHwnd(p_uMsg, p_lParam));
				p_bHandled = FALSE;
				return 0;
			}
			applyThemeIfNeeded(getDialogHwnd(p_uMsg, p_lParam));
			return FlyTheme::handleCtlColor(p_uMsg, p_wParam, p_lParam);
		}

		BEGIN_MSG_MAP(CFlyThemeDlg)
			MESSAGE_HANDLER(WM_INITDIALOG, onInitDialog)
			MESSAGE_HANDLER(WM_SHOWWINDOW, onShowWindow)
			MESSAGE_HANDLER(WM_ACTIVATE, onActivate)
			MESSAGE_HANDLER(FlyTheme::WM_FLY_THEME_CHANGED, onThemeChanged)
			MESSAGE_HANDLER(WM_CTLCOLORDLG, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLORSTATIC, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLORBTN, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLOREDIT, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLORLISTBOX, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLORSCROLLBAR, onCtlColor)
			MESSAGE_HANDLER(WM_CTLCOLORMSGBOX, onCtlColor)
		END_MSG_MAP()

	private:
		HWND m_hThemeWnd;
		bool m_themeAppliedDark;
		bool m_themeInitialized;
};

#endif // DCPLUSPLUS_FLY_THEME_DLG_H
