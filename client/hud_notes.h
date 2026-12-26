/*
hud_notes.h - hints about keys, message boxes and the journal
Copyright (C) 2026 PrimeXT contributors
Derived from halflife-featureful, Half Life 1 SDK license (LICENSES/Half-Life-1-SDK.txt):
Half Life 1 SDK Copyright(c) Valve Corp. Free distribution only.
SPDX-License-Identifier: LicenseRef-Half-Life-1-SDK
*/

#pragma once

void HudNotes_Init( void );
void HudNotes_VidInit( void );
void HudNotes_Reset( void );
void HudNotes_Draw( float timeDelta );
bool HudNotes_KeyDown( int key, const char *binding );	// true: a message box has used the key
bool HudNotes_JournalIsOpen( void );
