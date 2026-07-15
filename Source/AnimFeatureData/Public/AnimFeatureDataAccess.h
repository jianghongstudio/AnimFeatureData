// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/UnrealType.h"

/**
 * FeatureData 命名与反射。
 * 注册进 FAnimFeatureDataSlot：ExternalProperty（ABP 整包）或 OwnedData。
 */
namespace AnimFeatureDataAccess
{
	inline const TCHAR* MirrorVarPrefix = TEXT("AnimFeatureData_");

	/** AnimBP / Generated 上的整包变量名：AnimFeatureData_AnimLocomotionContext */
	inline FName MakeMirrorVarName(const UScriptStruct* Struct)
	{
		if (!Struct)
		{
			return NAME_None;
		}
		FString Name = Struct->GetName();
		if (Name.StartsWith(TEXT("F")))
		{
			Name.RightChopInline(1);
		}
		if (Name.StartsWith(TEXT("AnimFeatureData_")))
		{
			return FName(*Name);
		}
		return FName(*(MirrorVarPrefix + Name));
	}

	inline FStructProperty* FindStructProperty(const UObject* Object, UScriptStruct* Struct)
	{
		if (!Object || !Struct)
		{
			return nullptr;
		}
		const FName VarName = MakeMirrorVarName(Struct);
		if (VarName.IsNone())
		{
			return nullptr;
		}
		if (FStructProperty* Prop = FindFProperty<FStructProperty>(Object->GetClass(), VarName))
		{
			if (Prop->Struct == Struct)
			{
				return Prop;
			}
		}
		return nullptr;
	}

	inline void* FindStructPropertyMemory(UObject* Object, UScriptStruct* Struct)
	{
		if (FStructProperty* Prop = FindStructProperty(Object, Struct))
		{
			return Prop->ContainerPtrToValuePtr<void>(Object);
		}
		return nullptr;
	}

	inline const void* FindStructPropertyMemory(const UObject* Object, UScriptStruct* Struct)
	{
		return FindStructPropertyMemory(const_cast<UObject*>(Object), Struct);
	}

	inline void ForEachProperty(const UScriptStruct* Struct, TFunctionRef<void(const FProperty*)> InFunc)
	{
		if (!Struct)
		{
			return;
		}
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			if (*It)
			{
				InFunc(*It);
			}
		}
	}

	inline bool IsBindableProperty(const FProperty* Prop)
	{
		if (!Prop || Prop->HasAnyPropertyFlags(CPF_Transient))
		{
			return false;
		}
		if (Prop->IsA<FBoolProperty>()
			|| Prop->IsA<FNumericProperty>()
			|| Prop->IsA<FNameProperty>()
			|| Prop->IsA<FStrProperty>()
			|| Prop->IsA<FTextProperty>())
		{
			return true;
		}
		return Prop->IsA<FStructProperty>();
	}
}
