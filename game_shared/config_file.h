/*
config_file.h - reading of optional configuration files (JSON and "name value" lists)
Copyright (C) 2026 PrimeXT contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include <rapidjson/document.h>

namespace config
{
	// Collects the errors of all files, so that they can be shown to the mapper
	// instead of getting lost between other messages.
	class ErrorList
	{
	public:
		void Add( std::string message ) { m_messages.push_back( std::move( message )); }
		// line 0: the error belongs to the whole file
		void Add( std::string_view fileName, int line, std::string_view message );
		void Clear() { m_messages.clear(); }
		bool Empty() const { return m_messages.empty(); }
		const std::vector<std::string> &Messages() const { return m_messages; }

	private:
		std::vector<std::string> m_messages;
	};

	// Comments and trailing commas are allowed. schemaText is a JSON schema (draft 4), nullptr skips the check.
	// Returns false if the document must not be used; a key that exists twice is reported, but no reason to fail.
	bool ParseJson( rapidjson::Document &document, std::string_view text, const char *schemaText, std::string_view fileName, ErrorList &errors );

	// One pair per line, "//" starts a comment, values may be quoted.
	// The callback returns an error message, or an empty string if it accepts the pair.
	using KeyValueCallback = std::function<std::string( const std::string &key, const std::string &value )>;
	bool ParseKeyValues( std::string_view text, std::string_view fileName, ErrorList &errors, const KeyValueCallback &callback );

	// whole string must be valid, "10abc" is not a number
	bool ParseInteger( const std::string &text, int &result );
	bool ParseBoolean( const std::string &text, bool &result );	// 0/1, true/false, yes/no, on/off
}
