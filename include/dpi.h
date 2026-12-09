/****************************************************************************/
/*                                                                          */
/*   Metapad X                                                              */
/*                                                                          */
/*   Copyright (C) 2026 12noon LLC                                          */
/*                                                                          */
/*   This program is free software: you can redistribute it and/or modify   */
/*   it under the terms of the GNU General Public License as published by   */
/*   the Free Software Foundation, either version 3 of the License, or      */
/*   (at your option) any later version.                                    */
/*                                                                          */
/*   This program is distributed in the hope that it will be useful,        */
/*   but WITHOUT ANY WARRANTY; without even the implied warranty of         */
/*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          */
/*   GNU General Public License for more details.                           */
/*                                                                          */
/*   You should have received a copy of the GNU General Public License      */
/*   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */
/*                                                                          */
/****************************************************************************/

/**
 * @file dpi.h
 * @brief High-DPI helpers: per-monitor DPI, DPI-scaled fonts and glyph images.
 *
 * Metapad X runs Per-Monitor (v2) DPI aware (see metapad.manifest): Windows does not
 * stretch its windows, so everything sized in pixels must be scaled for the DPI of the
 * monitor the window is on, and again when it moves to a monitor with another DPI
 * (WM_DPICHANGED).
 *
 * Sizes stored in the settings, such as the editor fonts' heights and the selection
 * margin, are pixels at 96 DPI (100%), as metapad always saved them.
 */

#ifndef DPI_H
#define DPI_H

#include <windows.h>
#include <commctrl.h>

/** The DPI of a window: that of the monitor it is on. */
UINT DpiForWindow(HWND hwnd);

/** Scales a length in pixels at 96 DPI to pixels at the given DPI. */
int ScaleForDpi(int n, UINT dpi);

/** A LOGFONT height from settings (pixels at 96 DPI), for ChooseFont at the system DPI. */
int FontHeightForChooseFont(int lfHeight96);

/** A height for settings (pixels at 96 DPI) from the point size ChooseFont returns. */
int FontHeightFromPoints(int nTenthsOfPoint);

/** Creates a font from a LOGFONT whose height is in pixels at 96 DPI, for the given DPI. */
HFONT CreateFontForDpi(const LOGFONT* plf96, UINT dpi);

/** The font for dialog controls at a DPI. Cached: do not delete it. */
HFONT GetDialogFontForDpi(UINT dpi);

/** Creates the system's status bar font at a DPI. The caller deletes it. */
HFONT CreateStatusFontForDpi(UINT dpi);

/**
 * Sets the dialog font on a dialog's controls, and keeps it at the dialog's DPI when the
 * dialog moves to a monitor with another DPI. Controls given a font of their own afterwards
 * keep it.
 */
void ApplyDialogFont(HWND hwndDlg);

/**
 * Creates an image list of icon-font glyphs (Segoe Fluent Icons, or Segoe MDL2 Assets on
 * Windows 10), size x size pixels each, drawn in a color with an alpha channel.
 */
HIMAGELIST CreateGlyphImageList(const WCHAR* glyphs, int count, int size, COLORREF color);

/**
 * Sets a window's big and small icons (WM_SETICON) to an icon resource, at the sizes Windows
 * draws them at a DPI, and destroys the icons they replace. Call it when the window is
 * created and on WM_DPICHANGED, and FreeWindowIcons when it is destroyed. The window's icons
 * must all be set by it, since it destroys the ones it replaces.
 */
void SetWindowIconsForDpi(HWND hwnd, HINSTANCE hinst, LPCWSTR pszIcon, UINT dpi);

/** Removes the icons SetWindowIconsForDpi set on a window, and destroys them. */
void FreeWindowIcons(HWND hwnd);

/** Frees the cached fonts. */
void FreeDpiResources(void);

#endif
