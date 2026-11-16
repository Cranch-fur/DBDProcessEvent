#pragma once
#include <cstdint>
#include <cstddef>






/*
	Minimal Unreal Engine types needed to read object/function names and parameters - no CppSDK required.
	Layout matches Dead by Daylight 5.7.2 and 6.7.2 (same engine layout for these members).
*/
namespace UE
{
	struct FString
	{
		wchar_t* Data;
		int32_t Num;   // includes the null terminator
		int32_t Max;
	};

	struct FName
	{
		int32_t ComparisonIndex;
		int32_t DisplayIndex;
		uint32_t Number;
	};

	struct UObject
	{
		void* VTable;
		uint32_t Flags;
		int32_t Index;
		UObject* Class;
		FName Name;
		uint8_t Pad_24[0x4];
		UObject* Outer;
	};

	struct TUObjectArray
	{
		void** Objects;
		uint8_t Pad_8[0x8];
		int32_t MaxElements;
		int32_t NumElements;
		int32_t MaxChunks;
		int32_t NumChunks;
	};

	struct TArrayRaw
	{
		void* Data;
		int32_t Num;
		int32_t Max;
	};

	/* Reflection (FProperty system) - used to read the parameters of a ProcessEvent call */
	struct FFieldClass
	{
		FName Name;   // e.g. "IntProperty", "StrProperty", "ObjectProperty"
	};

	struct FField
	{
		void* VTable;
		FFieldClass* ClassPrivate;
		uint8_t Owner[0x10];
		FField* Next;
		FName Name;
		int32_t ObjFlags;
	};

	struct FProperty
	{
		FField Field;
		int32_t ArrayDim;
		int32_t ElementSize;
		uint64_t PropertyFlags;
		uint8_t Pad_48[0x4];
		int32_t Offset;
		uint8_t Pad_50[0x30];
	};

	/* Data that follows FProperty in the specific property types (all start at 0x80) */
	struct FBoolPropertyData   { uint8_t FieldSize, ByteOffset, ByteMask, FieldMask; };
	struct FBytePropertyData   { UObject* Enum; };                              // UEnum*, may be null
	struct FEnumPropertyData   { FProperty* UnderlayingProperty; UObject* Enum; };
	struct FStructPropertyData { UObject* Struct; };                            // UScriptStruct*

	/* UStruct::ChildProperties (FField*) */
	constexpr size_t UStruct_ChildProperties = 0x58;
	/* UEnum::Names (TArray<TPair<FName, int64>>), each pair is 0x18 bytes */
	constexpr size_t UEnum_Names = 0x48;
	constexpr size_t UEnum_NamePairSize = 0x18;
	constexpr size_t UEnum_NamePairValue = 0x10;

	/* EPropertyFlags */
	constexpr uint64_t CPF_ConstParm     = 0x0000000000000002;
	constexpr uint64_t CPF_Parm          = 0x0000000000000080;
	constexpr uint64_t CPF_OutParm       = 0x0000000000000100;
	constexpr uint64_t CPF_ReturnParm    = 0x0000000000000400;
	constexpr uint64_t CPF_ReferenceParm = 0x0000000008000000;

	static_assert(offsetof(FField, Next) == 0x20, "FField::Next offset");
	static_assert(offsetof(FField, Name) == 0x28, "FField::Name offset");
	static_assert(offsetof(FProperty, ElementSize) == 0x3C, "FProperty::ElementSize offset");
	static_assert(offsetof(FProperty, PropertyFlags) == 0x40, "FProperty::PropertyFlags offset");
	static_assert(offsetof(FProperty, Offset) == 0x4C, "FProperty::Offset offset");
	static_assert(sizeof(FProperty) == 0x80, "FProperty size");

	static_assert(offsetof(UObject, Class) == 0x10, "UObject::Class offset");
	static_assert(offsetof(UObject, Name) == 0x18, "UObject::Name offset");
	static_assert(offsetof(UObject, Outer) == 0x28, "UObject::Outer offset");
	static_assert(offsetof(TUObjectArray, NumElements) == 0x14, "TUObjectArray::NumElements offset");
}
