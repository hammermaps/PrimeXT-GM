/*
 * Shared PXWM output backend entry point.
 * Copyright (C) 2026 PrimeXT contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <string>

bool WritePXWMFile(const char *source, std::string &error);
