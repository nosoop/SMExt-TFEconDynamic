/**
 * vim: set ts=4 :
 * =============================================================================
 * TF2 Econ Dynamic Extension
 * Copyright (C) 2023 nosoop.  All rights reserved.
 * =============================================================================
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License, version 3.0, as published by the
 * Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "pluginstring.h"

#include <mutex>
#include <unordered_map>
#include <vector>

PluginStringAttributeType g_PluginStringAttributeType;

namespace {

struct PluginStringEntry
{
	std::string text;
	attribute_data_union_t nativeValue;
	bool hasNativeValue;

	PluginStringEntry( const std::string &str = std::string() )
		: text( str )
		, nativeValue()
		, hasNativeValue( false )
	{
		nativeValue.asUint32 = 0;
	}
};

struct PluginStringTable
{
	std::mutex mutex;
	std::vector<PluginStringEntry> entries;
	std::unordered_map<std::string, uint32_t> indexes;
	const CEconItemAttributeDefinition *nativeStringDef;
	const ISchemaAttributeType *nativeStringType;

	PluginStringTable()
		: nativeStringDef( nullptr )
		, nativeStringType( nullptr )
	{
		// Index 0 is reserved for the empty string, pending native initialization.
		entries.emplace_back( "" );
		indexes.emplace( "", 0 );
	}
};

PluginStringTable &GetTable()
{
	static PluginStringTable s_Table;
	return s_Table;
}

// Must be called with the table lock held.
void EnsureNativeStringValueLocked(
		PluginStringTable &table,
		PluginStringEntry &entry,
		const CEconItemAttributeDefinition *pAttrDef )
{
	if ( entry.hasNativeValue || !table.nativeStringType )
	{
		return;
	}

	const CEconItemAttributeDefinition *pNativeDef =
			pAttrDef ? pAttrDef : table.nativeStringDef;

	attribute_data_union_t tmp;
	tmp.asUint32 = 0;

	table.nativeStringType->InitializeNewEconAttributeValue( &tmp );
	if ( table.nativeStringType->BConvertStringToEconAttributeValue(
			pNativeDef, entry.text.c_str(), &tmp, false ) )
	{
		entry.nativeValue = tmp;
		entry.hasNativeValue = true;
	}
	else
	{
		table.nativeStringType->UnloadEconAttributeValue( &tmp );
	}
}

} // namespace

void PluginStringAttributeType::SetNativeStringContext(
		const CEconItemAttributeDefinition *pDef,
		const ISchemaAttributeType *pType )
{
	PluginStringTable &table = GetTable();
	std::lock_guard<std::mutex> lock( table.mutex );
	table.nativeStringDef = pDef;
	table.nativeStringType = pType;
}

uint32_t PluginStringAttributeType::InternString( const char *pszValue ) const
{
	if ( !pszValue )
	{
		pszValue = "";
	}

	PluginStringTable &table = GetTable();
	std::lock_guard<std::mutex> lock( table.mutex );

	auto it = table.indexes.find( pszValue );
	if ( it != table.indexes.end() )
	{
		return it->second;
	}

	if ( table.entries.size() >= UINT32_MAX )
	{
		return 0;
	}

	uint32_t index = static_cast<uint32_t>( table.entries.size() );
	table.entries.emplace_back( pszValue );
	table.indexes.emplace( table.entries.back().text, index );
	return index;
}

bool PluginStringAttributeType::GetStringByIndex( uint32_t index, std::string *out ) const
{
	if ( out )
	{
		out->clear();
	}

	PluginStringTable &table = GetTable();
	std::lock_guard<std::mutex> lock( table.mutex );

	if ( index >= table.entries.size() )
	{
		return false;
	}

	if ( out )
	{
		*out = table.entries[index].text;
	}
	return true;
}

unsigned int PluginStringAttributeType::GetTypeUniqueIdentifier() const
{
	// Use a stable id unlikely to collide with the game's sequential ids.
	return 0x50534C54; // 'PSLT'
}

void PluginStringAttributeType::InitializeNewEconAttributeValue( attribute_data_union_t *out_pValue ) const
{
	if ( out_pValue )
	{
		out_pValue->asUint32 = 0;
	}
}

void PluginStringAttributeType::UnloadEconAttributeValue( attribute_data_union_t *out_pValue ) const
{
	// Values are inline string table indices; nothing to free.
}

bool PluginStringAttributeType::BConvertStringToEconAttributeValue(
		const CEconItemAttributeDefinition *pAttrDef,
		const char *pszValue,
		attribute_data_union_t *out_pValue,
		bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const
{
	if ( !out_pValue )
	{
		return false;
	}

	out_pValue->asUint32 = InternString( pszValue );
	return true;
}

bool PluginStringAttributeType::OnIterateAttributeValue(
		IEconItemAttributeIterator *pIterator,
		const CEconItemAttributeDefinition *pAttrDef,
		const attribute_data_union_t &value ) const
{
	if ( !pIterator )
	{
		return true;
	}

	PluginStringTable &table = GetTable();

	// Make sure the native string value for this entry exists before calling
	// into game code, and borrow its CAttribute_String pointer.
	attribute_data_union_t nativeValue;
	nativeValue.asUint32 = 0;

	{
		std::lock_guard<std::mutex> lock( table.mutex );

		uint32_t index = value.asUint32;
		if ( index >= table.entries.size() )
		{
			index = 0;
		}

		PluginStringEntry &entry = table.entries[index];
		EnsureNativeStringValueLocked( table, entry, pAttrDef );
		if ( entry.hasNativeValue )
		{
			nativeValue = entry.nativeValue;
		}
	}

	if ( !nativeValue.asBlobPointer )
	{
		// No native string type available or allocation failed. Fall back to
		// the untyped callback so the iterator is still notified of the value.
		return pIterator->OnIterateAttributeValue( pAttrDef, value.asUint32 );
	}

	const CAttribute_String *pStringValue =
			reinterpret_cast<const CAttribute_String *>( nativeValue.asBlobPointer );
	return pIterator->OnIterateAttributeValue( pAttrDef, *pStringValue );
}

void PluginStringAttributeType::ConvertEconAttributeValueToString(
		const CEconItemAttributeDefinition *pAttrDef,
		const attribute_data_union_t &value,
		std::string *out_ps ) const
{
	PluginStringTable &table = GetTable();
	std::lock_guard<std::mutex> lock( table.mutex );

	uint32_t index = value.asUint32;
	if ( index >= table.entries.size() )
	{
		index = 0;
	}

	PluginStringEntry &entry = table.entries[index];
	EnsureNativeStringValueLocked( table, entry, pAttrDef );

	if ( entry.hasNativeValue && table.nativeStringType )
	{
		table.nativeStringType->ConvertEconAttributeValueToString(
				pAttrDef ? pAttrDef : table.nativeStringDef, entry.nativeValue, out_ps );
	}
}

void PluginStringAttributeType::ConvertEconAttributeValueToByteStream(
		const attribute_data_union_t &value,
		std::string *out_psBytes ) const
{
	PluginStringTable &table = GetTable();
	std::lock_guard<std::mutex> lock( table.mutex );

	uint32_t index = value.asUint32;
	if ( index >= table.entries.size() )
	{
		index = 0;
	}

	PluginStringEntry &entry = table.entries[index];
	EnsureNativeStringValueLocked( table, entry, nullptr );

	if ( entry.hasNativeValue && table.nativeStringType )
	{
		table.nativeStringType->ConvertEconAttributeValueToByteStream(
				entry.nativeValue, out_psBytes );
	}
}

void PluginStringAttributeType::LoadEconAttributeValue(
		CEconItem *pTargetItem,
		const CEconItemAttributeDefinition *pAttrDef,
		const attribute_data_union_t &value ) const
{
	// Runtime CAttributeList values only require the iteration/conversion
	// paths. Loading into a CEconItem dynamic attribute is not supported for
	// plugin_string at this time.
}

void PluginStringAttributeType::LoadByteStreamToEconAttributeValue(
		CEconItem *pTargetItem,
		const CEconItemAttributeDefinition *pAttrDef,
		const std::string &sBytes ) const
{
	// See LoadEconAttributeValue().
}

bool PluginStringAttributeType::BSupportsGameplayModificationAndNetworking() const
{
	return true;
}

void PluginStringAttributeType::ConvertTypedValueToByteStream(
		const CAttribute_String &typedValue,
		std::string *out_psBytes ) const
{
	// Trailing ISchemaAttributeTypeBase<T> slot; not used by plugin_string.
}

void PluginStringAttributeType::ConvertByteStreamToTypedValue(
		const std::string &sBytes,
		CAttribute_String *out_pTypedValue ) const
{
	// Trailing ISchemaAttributeTypeBase<T> slot; not used by plugin_string.
}
