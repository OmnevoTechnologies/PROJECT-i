#pragma once

// Conversions between Unreal types and ShipCore's plain C++ types.

#include "CoreMinimal.h"
#include "ShipCore/Vec3.h"

#include <string>

namespace ProjectIConvert
{
	inline std::string ToStd(const FString& Value)
	{
		return std::string(TCHAR_TO_UTF8(*Value));
	}

	inline std::string ToStd(const FName& Value)
	{
		return ToStd(Value.ToString());
	}

	inline FString ToFString(const std::string& Value)
	{
		return FString(UTF8_TO_TCHAR(Value.c_str()));
	}

	inline shipcore::Vec3 ToVec3(const FVector& Value)
	{
		return {Value.X, Value.Y, Value.Z};
	}

	inline FVector ToFVector(const shipcore::Vec3& Value)
	{
		return FVector(Value.x, Value.y, Value.z);
	}
}
