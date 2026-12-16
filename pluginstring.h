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

#ifndef _INCLUDE_TF2ECONDYNAMIC_PLUGINSTRING_H_
#define _INCLUDE_TF2ECONDYNAMIC_PLUGINSTRING_H_

#include <stdint.h>
#include <string>

class CEconItem;
class CEconItemAttributeDefinition;
class CAttribute_String;
class CAttribute_DynamicRecipeComponent;
class CAttribute_ItemSlotCriteria;
class CAttribute_WorldItemPlacement;
class IEconItemAttributeIterator;

typedef uint32_t attrib_value_t;

// Mirrors attribute_data_union_t in the TF2 econ headers.
union attribute_data_union_t
{
	float asFloat;
	uint32_t asUint32;
	uint8_t *asBlobPointer;
};

// Mirrors the TF2 server ISchemaAttributeType / ISchemaAttributeTypeBase<T>
// vtable layout. Objects of these types are only ever accessed through the
// game's existing virtual table entries; we never link against the game.
class ISchemaAttributeType
{
public:
	virtual ~ISchemaAttributeType() {}

	virtual unsigned int GetTypeUniqueIdentifier() const = 0;
	virtual void LoadEconAttributeValue( CEconItem *pTargetItem, const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value ) const = 0;
	virtual void ConvertEconAttributeValueToByteStream( const attribute_data_union_t &value, std::string *out_psBytes ) const = 0;
	virtual bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode = false ) const = 0;
	virtual void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value, std::string *out_ps ) const = 0;
	virtual void LoadByteStreamToEconAttributeValue( CEconItem *pTargetItem, const CEconItemAttributeDefinition *pAttrDef, const std::string &sBytes ) const = 0;
	virtual void InitializeNewEconAttributeValue( attribute_data_union_t *out_pValue ) const = 0;
	virtual void UnloadEconAttributeValue( attribute_data_union_t *out_pValue ) const = 0;
	virtual bool OnIterateAttributeValue( IEconItemAttributeIterator *pIterator, const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value ) const = 0;
	virtual bool BSupportsGameplayModificationAndNetworking() const { return false; }

	// Present on concrete ISchemaAttributeTypeBase<T> implementations.
	virtual void ConvertTypedValueToByteStream( const CAttribute_String &typedValue, std::string *out_psBytes ) const = 0;
	virtual void ConvertByteStreamToTypedValue( const std::string &sBytes, CAttribute_String *out_pTypedValue ) const = 0;
};

// Mirrors IEconItemAttributeIterator's vtable layout.
class IEconItemAttributeIterator
{
public:
	virtual ~IEconItemAttributeIterator() {}

	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, float value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const uint64_t &value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const CAttribute_String &value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const CAttribute_DynamicRecipeComponent &value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const CAttribute_ItemSlotCriteria &value ) = 0;
	virtual bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const CAttribute_WorldItemPlacement &value ) = 0;
};

class PluginStringAttributeType : public ISchemaAttributeType
{
public:
	PluginStringAttributeType() {}

	static const char *GetTypeName() { return "plugin_string"; }

	void SetNativeStringContext( const CEconItemAttributeDefinition *pDef, const ISchemaAttributeType *pType );

	uint32_t InternString( const char *pszValue ) const;
	bool GetStringByIndex( uint32_t index, std::string *out ) const;

	virtual unsigned int GetTypeUniqueIdentifier() const override;
	virtual void LoadEconAttributeValue( CEconItem *pTargetItem, const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value ) const override;
	virtual void ConvertEconAttributeValueToByteStream( const attribute_data_union_t &value, std::string *out_psBytes ) const override;
	virtual bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode = false ) const override;
	virtual void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value, std::string *out_ps ) const override;
	virtual void LoadByteStreamToEconAttributeValue( CEconItem *pTargetItem, const CEconItemAttributeDefinition *pAttrDef, const std::string &sBytes ) const override;
	virtual void InitializeNewEconAttributeValue( attribute_data_union_t *out_pValue ) const override;
	virtual void UnloadEconAttributeValue( attribute_data_union_t *out_pValue ) const override;
	virtual bool OnIterateAttributeValue( IEconItemAttributeIterator *pIterator, const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t &value ) const override;
	virtual bool BSupportsGameplayModificationAndNetworking() const override;

	virtual void ConvertTypedValueToByteStream( const CAttribute_String &typedValue, std::string *out_psBytes ) const override;
	virtual void ConvertByteStreamToTypedValue( const std::string &sBytes, CAttribute_String *out_pTypedValue ) const override;
};

extern PluginStringAttributeType g_PluginStringAttributeType;

#endif // _INCLUDE_TF2ECONDYNAMIC_PLUGINSTRING_H_
