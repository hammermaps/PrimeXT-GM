/*
hud_text.h - text of the HUD with line breaks
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <string>
#include <vector>

int HudText_Width( const std::string &text );
int HudText_LineHeight( void );
// breaks at spaces and at the line ends of the text
std::vector<std::string> HudText_Split( const std::string &text, int maxWidth );
void HudText_Draw( int x, int y, const std::string &text, int r, int g, int b );
bool HudText_ReadFile( const std::string &path, std::string &text );
