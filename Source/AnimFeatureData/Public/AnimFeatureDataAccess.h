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
	/** 旧镜像名前缀；仅用于 Sync 清理遗留 AnimFeatureData_* 变量。 */
	inline const TCHAR* LegacyMirrorVarPrefix = TEXT("AnimFeatureData_");

	/**
	 * AnimBP / Generated 上的整包变量名。
	 * 优先 USTRUCT meta FeatureDataMirrorName（完整变量名）；否则 Struct->GetName()。
	 */
	inline FName MakeMirrorVarName(const UScriptStruct* Struct)
	{
		if (!Struct)
		{
			return NAME_None;
		}
		if (Struct->HasMetaData(TEXT("FeatureDataMirrorName")))
		{
			const FString CustomMirrorName = Struct->GetMetaData(TEXT("FeatureDataMirrorName"));
			if (!CustomMirrorName.IsEmpty())
			{
				return FName(*CustomMirrorName);
			}
		}
		return FName(*Struct->GetName());
	}

	inline bool IsCompatibleStructProperty(const FStructProperty* Prop, const UScriptStruct* Struct)
	{
		if (!Prop || !Prop->Struct || !Struct)
		{
			return false;
		}
		return Prop->Struct == Struct || Prop->Struct->IsChildOf(Struct);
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
			if (IsCompatibleStructProperty(Prop, Struct))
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
		if (FStructProperty* Prop = FindStructProperty(Object, Struct))
		{
			return Prop->ContainerPtrToValuePtr<void>(Object);
		}
		return nullptr;
	}
}
