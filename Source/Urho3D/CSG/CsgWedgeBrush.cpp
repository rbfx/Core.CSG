// Copyright (c) 2025-2026 the rbfx project.
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT> or the accompanying LICENSE file.

#include "Urho3D/CSG/CsgWedgeBrush.h"
#include <Urho3D/Core/Context.h>

namespace Urho3D
{

CsgWedgeBrush::CsgWedgeBrush(Context* context)
    : CsgProceduralBrush(context)
{
}

CsgWedgeBrush::~CsgWedgeBrush() = default;

void CsgWedgeBrush::RegisterObject(Context* context)
{
    context->AddFactoryReflection<CsgWedgeBrush>(Category_Scene);

    const CsgWedgeParams defaults;
    URHO3D_COPY_BASE_ATTRIBUTES(CsgProceduralBrush);
    URHO3D_ACCESSOR_ATTRIBUTE("Size", GetSize, SetSize, Vector3, defaults.size_, AM_DEFAULT);
    URHO3D_ACCESSOR_ATTRIBUTE("Center", GetCenter, SetCenter, Vector3, defaults.center_, AM_DEFAULT);
}

void CsgWedgeBrush::SetSize(const Vector3& size)
{
    CsgWedgeParams params = params_;
    params.size_ = size;
    SetParams(params);
}

void CsgWedgeBrush::SetCenter(const Vector3& center)
{
    CsgWedgeParams params = params_;
    params.center_ = center;
    SetParams(params);
}

void CsgWedgeBrush::SetParams(const CsgWedgeParams& params)
{
    CsgWedgeParams sanitized = params;
    CsgSanitizeWedgeParams(sanitized);
    if (sanitized == params_)
        return;

    params_ = sanitized;
    OnParametersChanged();
}

void CsgWedgeBrush::GetHandles(ea::vector<CsgShapeHandle>& handles) const
{
    const Vector3 h = params_.size_ * 0.5f;
    const Vector3 faceOffsets[6] = {
        Vector3(-h.x_, -h.y_ / 3.0f, h.z_ / 3.0f),
        Vector3(h.x_, -h.y_ / 3.0f, h.z_ / 3.0f),
        Vector3(0.0f, -h.y_, -h.z_),
        Vector3(0.0f, 0.0f, h.z_),
        Vector3(0.0f, h.y_, h.z_),
        Vector3(0.0f, -h.y_, 0.0f),
    };
    GetBoxHandles(handles, params_.center_, faceOffsets);
}

void CsgWedgeBrush::GetHandleGroups(ea::vector<ea::string>& groups) const
{
    groups = {"Face", "Size"};
}

bool CsgWedgeBrush::MoveHandles(const ea::vector<unsigned>& ids, const Vector3& localDelta)
{
    ea::vector<unsigned> unique;
    if (!PrepareHandleMove(ids, localDelta, unique))
        return false;

    ea::vector<CsgShapeHandle> handles;
    GetHandles(handles);
    CsgWedgeParams params = params_;
    if (!MoveBoxHandles(handles, unique, localDelta, params.size_, params.center_, CsgWedgeParams::MinSize,
            CsgWedgeParams::MaxSize))
        return false;

    if (!IsFinite(params.size_) || !IsFinite(params.center_))
        return false;
    CsgSanitizeWedgeParams(params);
    if (params == params_)
        return false;
    CsgShapeMesh mesh;
    if (!CsgGenerateWedge(params, mesh))
        return false;

    SetParams(params);
    return true;
}

bool CsgWedgeBrush::Recenter(Vector3& localOffset)
{
    CsgWedgeParams params;
    Vector3 center;
    if (!PrepareRecenter(params_, &CsgGenerateWedge, params, center))
        return false;

    SetParams(params);
    localOffset = center;
    return true;
}

void CsgWedgeBrush::SanitizeParameters() { CsgSanitizeWedgeParams(params_); }

bool CsgWedgeBrush::GenerateMesh(CsgShapeMesh& mesh) const { return CsgGenerateWedge(params_, mesh); }

} // namespace Urho3D
