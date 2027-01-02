#include "GridWorkshopGeometry.h"
#include "GridItemWorkshopReport.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Serialization/JsonWriter.h"

namespace
{
	using FMaskWriter = TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>;

	void WritePosition(FMaskWriter& Writer, const FVector3f& P)
	{
		Writer.WriteArrayStart();
		Writer.WriteValue(P.X);
		Writer.WriteValue(P.Y);
		Writer.WriteValue(P.Z);
		Writer.WriteArrayEnd();
	}

	void WriteUV(FMaskWriter& Writer, const FVector2f& UV)
	{
		Writer.WriteArrayStart();
		Writer.WriteValue(UV.X);
		Writer.WriteValue(UV.Y);
		Writer.WriteArrayEnd();
	}
}

void GridWorkshopGeometry::Inspect(const UStaticMesh& Mesh, const FString& Group, FGridWorkshopReport& Report, FString* MaskSource)
{
	if (MaskSource)
		MaskSource->Reset();
	const FMeshDescription* Description = Mesh.GetNumSourceModels() > 0 ? Mesh.GetMeshDescription(0) : nullptr;
	if (!Description || Description->Triangles().Num() == 0)
	{
		Report.Add(Group, TEXT("Source LOD0 / UV0"), TEXT("Non disponible"), {}, TEXT("Aucun fallback sur le LOD de rendu"));
		return;
	}
	const FStaticMeshConstAttributes Attributes(*Description);
	const auto UVs = Attributes.GetVertexInstanceUVs();
	const auto Positions = Description->GetVertexPositions();
	const auto Normals = Attributes.GetVertexInstanceNormals();
	const auto Tangents = Attributes.GetVertexInstanceTangents();
	const auto Slots = Attributes.GetPolygonGroupMaterialSlotNames();
	Report.Add(Group, TEXT("Source LOD0 / triangles"), FString::FromInt(Description->Triangles().Num()));
	const FVector Scale = Mesh.GetSourceModel(0).BuildSettings.BuildScale3D;
	Report.Add(Group, TEXT("Source LOD0 / BuildScale3D"), Scale.ToString(), {}, TEXT("Positions sources avant cette échelle de build"));
	if (!UVs.IsValid() || UVs.GetNumChannels() == 0 || !Positions.IsValid() || !Slots.IsValid())
	{
		Report.Add(Group, TEXT("Source LOD0 / UV0"), TEXT("Non disponible"), {}, TEXT("Attribut source absent"));
		return;
	}

	int32 Invalid = 0, DegenerateUV = 0, Outside = 0, DegenerateGeometry = 0;
	int32 BadNormals = 0, BadTangents = 0, Read = 0;
	FVector2f MinUV(MAX_flt, MAX_flt), MaxUV(-MAX_flt, -MAX_flt);
	FBox RawBounds(ForceInit);
	FString Pending;
	TSharedPtr<FMaskWriter> Writer;
	if (MaskSource)
	{
		Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Pending);
		Writer->WriteObjectStart();
		Writer->WriteValue(TEXT("schema"), TEXT("GrimrockArmamentUV0.v1"));
		Writer->WriteValue(TEXT("mesh"), Mesh.GetPathName());
		Writer->WriteValue(TEXT("position_space"), TEXT("UE source LOD0 en cm avant BuildScale3D"));
		Writer->WriteValue(TEXT("uv_origin"), TEXT("top_left"));
		Writer->WriteArrayStart(TEXT("build_scale"));
		Writer->WriteValue(Scale.X);
		Writer->WriteValue(Scale.Y);
		Writer->WriteValue(Scale.Z);
		Writer->WriteArrayEnd();
		Writer->WriteArrayStart(TEXT("triangles"));
	}
	for (const FTriangleID Id : Description->Triangles().GetElementIDs())
	{
		const TArrayView<const FVertexInstanceID> Instances = Description->GetTriangleVertexInstances(Id);
		if (Instances.Num() != 3)
		{
			++Invalid;
			continue;
		}
		FVector3f XYZ[3];
		FVector2f UV[3];
		bool bInvalid = false, bOutside = false;
		for (int32 I = 0; I < 3; ++I)
		{
			XYZ[I] = Positions[Description->GetVertexInstanceVertex(Instances[I])];
			UV[I] = UVs.Get(Instances[I], 0);
			bInvalid |= XYZ[I].ContainsNaN() || UV[I].ContainsNaN();
			bOutside |= UV[I].X < -1.e-5f || UV[I].Y < -1.e-5f || UV[I].X > 1.00001f || UV[I].Y > 1.00001f;
			if (Normals.IsValid())
			{
				const FVector3f N = Normals[Instances[I]];
				BadNormals += N.ContainsNaN() || N.IsNearlyZero() ? 1 : 0;
			}
			if (Tangents.IsValid())
			{
				const FVector3f T = Tangents[Instances[I]];
				BadTangents += T.ContainsNaN() || T.IsNearlyZero() ? 1 : 0;
			}
		}
		if (bInvalid)
		{
			++Invalid;
			continue;
		}
		++Read;
		Outside += bOutside ? 1 : 0;
		const FVector2f U = UV[1] - UV[0], V = UV[2] - UV[0];
		DegenerateUV += FMath::Abs(double(U.X) * V.Y - double(U.Y) * V.X) <= 2.e-12 ? 1 : 0;
		DegenerateGeometry += FVector3f::CrossProduct(XYZ[1] - XYZ[0], XYZ[2] - XYZ[0]).SizeSquared() <= 1.e-16f ? 1 : 0;
		for (int32 I = 0; I < 3; ++I)
		{
			MinUV.X = FMath::Min(MinUV.X, UV[I].X);
			MinUV.Y = FMath::Min(MinUV.Y, UV[I].Y);
			MaxUV.X = FMath::Max(MaxUV.X, UV[I].X);
			MaxUV.Y = FMath::Max(MaxUV.Y, UV[I].Y);
			RawBounds += FVector(XYZ[I]);
		}
		if (Writer)
		{
			Writer->WriteObjectStart();
			Writer->WriteValue(TEXT("id"), Id.GetValue());
			Writer->WriteValue(TEXT("slot"), Slots[Description->GetTrianglePolygonGroup(Id)].ToString());
			Writer->WriteArrayStart(TEXT("xyz"));
			for (const FVector3f& P : XYZ)
				WritePosition(*Writer, P);
			Writer->WriteArrayEnd();
			Writer->WriteArrayStart(TEXT("uv"));
			for (const FVector2f& UVPoint : UV)
				WriteUV(*Writer, UVPoint);
			Writer->WriteArrayEnd();
			Writer->WriteObjectEnd();
		}
	}
	Report.Add(Group, TEXT("Source LOD0 / UV0"), FString::Printf(TEXT("%d/%d triangles lus"), Read, Description->Triangles().Num()), {},
		TEXT("UV du modèle source, V=0 en haut ; pas de preuve de recouvrement ou de rendu"));
	Report.Add(Group, TEXT("Source LOD0 / triangles UV invalides / dégénérés / hors [0,1]"),
		FString::Printf(TEXT("%d / %d / %d"), Invalid, DegenerateUV, Outside), {}, TEXT("Relevé brut ; tiling possible hors [0,1], à examiner avant masque"));
	Report.Add(Group, TEXT("Source LOD0 / triangles géométriques dégénérés"), FString::FromInt(DegenerateGeometry));
	Report.Add(Group, TEXT("Source LOD0 / normales nulles ou non finies"), Normals.IsValid() ? FString::FromInt(BadNormals) : FString(TEXT("Non disponible")));
	Report.Add(
		Group, TEXT("Source LOD0 / tangentes nulles ou non finies"), Tangents.IsValid() ? FString::FromInt(BadTangents) : FString(TEXT("Non disponible")));
	if (Read > 0)
	{
		Report.Add(Group, TEXT("Source LOD0 / UV0 min et max"), MinUV.ToString() + TEXT(" ; ") + MaxUV.ToString());
		Report.Add(Group, TEXT("Source LOD0 / bornes XYZ (cm)"), RawBounds.Min.ToString() + TEXT(" ; ") + RawBounds.Max.ToString(), {},
			TEXT("X largeur, Y épaisseur, Z hauteur selon MESH01 ; pose et origine à confirmer visuellement"));
	}
	if (Writer)
	{
		Writer->WriteArrayEnd();
		Writer->WriteObjectEnd();
		if (Writer->Close() && Invalid == 0 && Read > 0)
			*MaskSource = MoveTemp(Pending);
	}
}
