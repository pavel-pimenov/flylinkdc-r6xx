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

#ifndef DCPLUSPLUS_DCPP_COMPILER_FLYLINKDC_H
#define DCPLUSPLUS_DCPP_COMPILER_FLYLINKDC_H

#pragma once

#include "version.h"

//#define FLYLINKDC_TRACE_ENABLE

#ifndef BOOST_NO_RTTI
#define BOOST_NO_RTTI 1
#endif

#ifndef BOOST_ALL_NO_LIB
#define BOOST_ALL_NO_LIB
#endif

#ifdef _WIN32
#ifndef BOOST_USE_WINDOWS_H
#define BOOST_USE_WINDOWS_H
#endif
#endif


#if defined(_MSC_VER) || defined(__INTEL_COMPILER)
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
# pragma warning(disable: 4996)
# pragma warning(disable: 4481) // nonstandard extension used: override specifier 'override'
# pragma warning(disable: 4711) // function 'xxx' selected for automatic inline expansion
# pragma warning(disable: 4786) // identifier was truncated to '255' characters in the debug information
# pragma warning(disable: 4290) // C++ Exception Specification ignored
# pragma warning(disable: 4127) // constant expression
# pragma warning(disable: 4710) // function not inlined
# pragma warning(disable: 4503) // decorated name length exceeded, name was truncated
# pragma warning(disable: 4428) // universal-character-name encountered in source
# pragma warning(disable: 4201) // nonstadard extension used : nameless struct/union

# pragma warning(disable: 4244) // 'argument' : conversion from 'int' to 'unsigned short', possible loss of data
# pragma warning(disable: 4512) // 'boost::detail::future_object_base::relocker' : assignment operator could not be generated
# pragma warning(disable: 4100) //  unreferenced formal parameter

#ifdef __INTEL_COMPILER
# pragma warning(disable: 869)  // [IntelC++ 2012 beta2]
# pragma warning(disable: 734)  // [IntelC++ 2012 beta2]
# pragma warning(disable: 1195) // [IntelC++ 2012 beta2]
#endif

#ifdef _WIN64
# pragma warning(disable: 4267) // conversion from 'xxx' to 'yyy', possible loss of data
#endif

#if _MSC_VER == 1900
#if _MSC_FULL_VER < 190023918
#error Visual Studio 2015 Update 2 is required
// https://www.visualstudio.com/en-us/news/vs2015-update2-vs.aspx
#endif

# pragma warning(disable: 4592) // 'trustedKeyprint' : symbol will be dynamically initialized(implementation limitation)

// https://connect.microsoft.com/VisualStudio/feedback/details/1892487/code-generated-by-msvc-doesnt-operate-atomically-on-std-atomic-t-object-when-sizeof-t-n-alignof-t-n-n-2-4-8
// Enable a bugfix in VS2015 update 2, remove in the next version of VS2015
#define _ENABLE_ATOMIC_ALIGNMENT_FIX
#endif

#if _MSC_VER >= 1900
# pragma warning(disable: 4458) // C4458: declaration of 'nativeImage' hides class member
#endif

// VC++2015
# pragma warning(disable: 4091) // 'typedef ': ignored on left of 'tagDTI_ADTIWUI' when no variable is declared

#define BOOST_CONFIG_SUPPRESS_OUTDATED_MESSAGE 1


#include <cstdint>
#if defined(_MSC_VER) && !defined(__clang__)
typedef signed __int8 int8_t;
typedef signed __int16 int16_t;
typedef signed __int32 int32_t;
typedef signed __int64 int64_t;
typedef unsigned __int8 uint8_t;
typedef unsigned __int16 uint16_t;
typedef unsigned __int32 uint32_t;
typedef unsigned __int64 uint64_t;
#endif

#ifdef _MSC_VER
# pragma warning (disable : 4512)
# pragma warning (disable : 4505)
# pragma warning (disable : 4100)
# ifdef _WIN64
#  ifndef _DEBUG
#   pragma warning (disable : 4267)
#   pragma warning (disable : 4244)
#  endif
# endif
#endif
//End
#ifdef __INTEL_COMPILER
# pragma warning(disable: 383) //value copied to temporary, reference to temporary used
# pragma warning(disable: 981) //operands are evaluated in unspecified order
# pragma warning(disable: 1418) //external definition with no prior declaration
# pragma warning(disable: 69) //integer conversion resulted in truncation
# pragma warning(disable: 810)
# pragma warning(disable: 811)
# pragma warning(disable: 504)
# pragma warning(disable: 809)
# pragma warning(disable: 654)
# pragma warning(disable: 181)
# pragma warning(disable: 304)
# pragma warning(disable: 444)
# pragma warning(disable: 373)
# pragma warning(disable: 174)
# pragma warning(disable: 1599)
# pragma warning(disable: 1461)
# pragma warning(disable: 869)
# pragma warning(disable: 584) //warning #584: omission of exception specification is incompatible with previous function 
# pragma warning(disable: 2259) //non-pointer conversion from "int" to "Flags::MaskType={uint16_t={unsigned short}}" may lose significant bits
# pragma warning(disable: 2267) //remark #2267: the declaration of the copy assignment operator for "StringOutputStream" has been suppressed because member "StringOutputStream::str" has reference type
# pragma warning(disable: 1) //remark #1: last line of file ends without a newline
# pragma warning(disable: 593) //remark #593: variable "bHandled" was set but never used
# pragma warning(disable: 2266) //remark #2266: the declaration of the copy assignment operator for "StringTask" has been suppressed because member "StringTask::str" is const
# pragma warning(disable: 1572) // remark #1572: floating-point equality and inequality comparisons are unreliable
# pragma warning(disable: 2268) //remark #2268: the declaration of the copy assignment operator for "MessageTask" has been suppressed because that of "StringTask" was suppressed
# pragma warning(disable: 1419) //remark #1419: external declaration in primary source file
# pragma warning(disable: 2259)
# pragma warning(disable: 2605)
# pragma warning(disable: 2602)
# pragma warning(disable: 2599)
# pragma warning(disable: 377)
# pragma warning(disable: 381)
# pragma warning(disable: 693)
# pragma warning(disable: 1879)
# pragma warning(disable: 1628)
# pragma warning(disable: 2407)
# pragma warning(disable: 367)
#endif
#endif // _MSC_VER || __INTEL_COMPILER

#define FLYLINKDC_USE_TORRENT

// #define FLYLINKDC_USE_DEAD_CODE
// #define FLYLINKDC_USE_DNS
#define FLYLINKDC_USE_AUTO_FOLLOW
#define FLYLINKDC_USE_DROP_SLOW
#define FLYLINKDC_USE_STATS_FRAME
#define FLYLINKDC_USE_SQLITE
//#define FLYLINKDC_USE_NETLIMITER
//#define FLYLINKDC_USE_ASK_SLOT // отключаем автопопрошайку
#define FLYLINKDC_USE_USE_UNORDERED_SET_SHAREMANAGER
//#define FLYLINKDC_USE_ONLINE_SWEEP_DB // Удалять файлы из базы данных если они пропали из каталога.
//#define FLYLINKDC_USE_VACUUM

#define FLYLINKDC_USE_DOS_GUARD // Включаем защиту от DoS атаки старых версий - http://www.fly-server.ru/2011/01/flylinkdc-dos.html
#define PPA_USER_COMMANDS_HUBS_SET
#define FLYLINKDC_USE_IPFILTER
# define FLYLINKDC_USE_LASTIP_AND_USER_RATIO
# ifdef FLYLINKDC_USE_LASTIP_AND_USER_RATIO
#  define FLYLINKDC_USE_COLUMN_RATIO
//#  define FLYLINKDC_USE_SHOW_UD_RATIO
# endif // FLYLINKDC_USE_LASTIP_AND_USER_RATIO

#ifdef _DEBUG
//# define FLYLINKDC_USE_HIGH_LOAD_FOR_SEARCH_ENGINE_IN_DEBUG // Отдаем на поиск больше данных - в релизе никогда не включать
#endif

#define SPEED_APPROXIMATION_INTERVAL_S 30

# define FLYLINKDC_USE_PROVIDER_RESOURCES
//# define FLYLINKDC_USE_THEME_MANAGER

#define USE_SETTINGS_PATH_TO_UPDATA_DATA

#define RIP_USE_STREAM_SUPPORT_DETECTION
//
#define RIP_USE_CONNECTION_AUTODETECT

//#define RIP_USE_PORTAL_BROWSER
//#define FLYLINKDC_USE_CS_CLIENT_SOCKET
//#define FLYLINKDC_USE_VIEW_AS_TEXT_OPTION

// http://msdn.microsoft.com/en-us/library/ee681827(VS.85).aspx#limits
#define FULL_MAX_PATH (32760 + 255 + 255 + 8) // Maximum path name length + Maximum file size + Mashine name overhed in UNC path + UNC header
#define USE_SUPPORT_HUB
//#define NIGHTORION_INTERNAL_TRANSLATE_SOCKET_ERRORS // Включить когда будет готов перевод.

#define FLYLINKDC_USE_APPDATA

#define FLYLINKDC_LOG_IN_SQLITE_BASE

//#define NIGHTORION_USE_STATISTICS_REQUEST
//#define USE_OFFLINE_ICON_FOR_FILELIST  Нужна доработка. // not yet implemented, don't turn on

#define SSA_REMOVE_NEEDLESS_WORDS_FROM_VIDEO_AUDIO_INFO
#define SSA_NEW_WINAMP_PROC_FOR_TITLE_AND_FILENAME
// #define SSA_DONT_SHOW_MAGNET_ON_NO_FILE_IN_SHARE
//#define SSA_INCLUDE_FILE_SHARE_PAGE
#define SSA_IPGRANT_FEATURE

#define SCALOLAZ_PROPPAGE_TRANSPARENCY
#define SCALOLAZ_PROPPAGE_COLOR
#define SCALOLAZ_PROPPAGE_HELPLINK
#define SCALOLAZ_HASH_HELPLINK
#define SCALOLAZ_HUB_SWITCH_BTN

#define SCALOLAZ_HUB_MODE
#define SCALOLAZ_SPEEDLIMIT_DLG // Speed Limit (Up/Dnl) control for StatusBar
#define SCALOLAZ_MEDIAVIDEO_ICO // HD, SD icons on files in filelist
#define SCALOLAZ_CHAT_REFFERING_TO_NICK
#define SCALOLAZ_BB_COLOR_BUTTON

// #define FLYLINKDC_USE_SETTINGS_AUTO_UPDATE
//#define USE_REBUILD_MEDIAINFO
#define FLYLINKDC_USE_MEDIAINFO_SERVER
#ifdef FLYLINKDC_USE_MEDIAINFO_SERVER
// #define FLYLINKDC_USE_MEDIAINFO_SERVER_COLLECT_LOST_LOCATION // Не собирается стата (некому обрабатывать)
#define FLYLINKDC_USE_GATHER_STATISTICS
#endif
#ifdef FLYLINKDC_BETA
#define FLYLINKDC_COLLECT_UNKNOWN_TAG
#ifdef _DEBUG
#define FLYLINKDC_COLLECT_UNKNOWN_FEATURES
#endif
#endif
#ifdef _DEBUG
// #define FLYLINKDC_USE_GATHER_IDENTITY_STAT
#endif
//#define FLYLINKDC_USE_SQL_EXPLORER
//#define FLYLINKDC_USE_LIST_VIEW_WATER_MARK // Свистелку отрубить
//#define FLYLINKDC_USE_LIST_VIEW_MATTRESS   // Отключаем полосатые листвью (бестолковая трата ресурсов)


#define FLYLINKDC_USE_CHECK_GDIIMAGE_LIVE
#ifdef _DEBUG
// #define FLYLINKDC_USE_COLLECT_STAT  // Собираем статистику команд коннектов и поиска для блокировки DDoS атак http://dchublist.ru/forum/viewtopic.php?f=6&t=1028&hilit=Ddos
// #define FLYLINKDC_USE_LOG_FOR_DUPLICATE_TTH_SEARCH
// #define FLYLINKDC_USE_LOG_FOR_DUPLICATE_FILE_SEARCH
#endif

#define FLYLINKDC_SUPPORT_HUBTOPIC
//#define FLYLINKDC_USE_ANTIVIRUS_DB
#define FLYLINKDC_USE_GEO_IP
#define FLYLINKDC_USE_DDOS_DETECT
// TODO #define FLYLINKDC_USE_GPU_TTH

#define FLYLINKDC_USE_EXT_JSON
#define FLYLINKDC_USE_XXX_ICON
#define FLYLINKDC_USE_EXTERNAL_MAIN_ICON
#define FLYLINKDC_USE_SOCKET_COUNTER

//#define FLYLINKDC_USE_LOCATION_DIALOG

// Make sure we're using the templates from algorithm...
#ifdef min
# undef min
#endif
#ifdef max
# undef max
#endif


#endif // DCPLUSPLUS_DCPP_COMPILER_FLYLINKDC_H
