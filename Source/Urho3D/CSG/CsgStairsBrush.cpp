// Copyright (c) 2025-2026 the rbfx project.
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT> or the accompanying LICENSE file.

#include "Urho3D/CSG/CsgStairsBrush.h"
#include <Urho3D/Core/Context.h>

namespace Urho3D
{

CsgStairsBrush::CsgStairsBrush(Context* context)
    : CsgProceduralBrush(context)
{
}

CsgStairsBrush::~CsgStairsBrush() = default;

void CsgStairsBrush::RegisterObject(Context* context)
{
    context->AddFactoryReflection<CsgStairsBrush>(Category_Scene);

    const CsgStairsParams defaults;
    URHO3D_COPY_BASE_ATTRIBUTES(CsgProceduralBrush);
    URHO3D_ACCESSOR_ATTRIBUTE("Size", GetSize, SetSize, Vector3, defaults.size_, AM_DEFAULT);
    URHO3D_ACCESSOR_ATTRIBUTE("Center", GetCenter, SetCenter, Vector3, defaults.center_, AM_DEFAULT);
    URHO3D_ACCESSOR_ATTRIBUTE("Steps", GetSteps, SetSteps, int, defaults.steps_, AM_DEFAULT);
}

void CsgStairsBrush::SetSize(const Vector3& size)
{
    CsgStairsParams params = params_;
    params.size_ = size;
    SetParams(params);
}

void CsgStairsBrush::SetCenter(const Vector3& center)
{
    CsgStairsParams params = params_;
    params.center_ = center;
    SetParams(params);
}

void CsgStairsBrush::SetSteps(int steps)
{
    CsgStairsParams params = params_;
    params.steps_ = steps;
    SetParams(params);
}

void CsgStairsBrush::SetParams(const CsgStairsParams& params)
{
    CsgStairsParams sanitized = params;
    CsgSanitizeStairsParams(sanitized);
    if (sanitized == params_)
        return;

    params_ = sanitized;
    OnParametersChanged();
}

void CsgStairsBrush::GetHandles(ea::vector<CsgShapeHandle>& handles) const
{
    const Vector3 h = params_.size_ * 0.5f;
    const float steps = static_cast<float>(params_.steps_);
    const Vector3 faceOffsets[6] = {
        Vector3(-h.x_, 0.0f, 0.0f),
        Vector3(h.x_, 0.0f, 0.0f),
        Vector3(0.0f, -h.y_ + h.y_ / steps, -h.z_),
        Vector3(0.0f, 0.0f, h.z_),
        Vector3(0.0f, h.y_, h.z_ - h.z_ / steps),
        Vector3(0.0f, -h.y_, 0.0f),
    };
    GetBoxHandles(handles, params_.center_, faceOffsets);
}

void CsgStairsBrush::GetHandleGroups(ea::vector<ea::string>& groups) const
{
    groups = {"Face", "Size"};
}

bool CsgStairsBrush::MoveHandles(const ea::vector<unsigned>& ids, const Vector3& localDelta)
{
    ea::vector<unsigned> unique;
    if (!PrepareHandleMove(ids, localDelta, unique))
        return false;

    ea::vector<CsgShapeHandle> handles;
    GetHandles(handles);
    CsgStairsParams params = params_;
    if (!MoveBoxHandles(handles, unique, localDelta, params.size_, params.center_, CsgStairsParams::MinSize,
            CsgStairsParams::MaxSize))
        return false;

    if (!IsFinite(params.size_) || !IsFinite(params.center_))
        return false;
    CsgSanitizeStairsParams(params);
    if (params == params_)
        return false;
    CsgShapeMesh mesh;
    if (!CsgGenerateStairs(params, mesh))
        return false;

    SetParams(params);
    return true;
}

bool CsgStairsBrush::Recenter(Vector3& localOffset)
{
    CsgStairsParams params;
    Vector3 center;
    if (!PrepareRecenter(params_, &CsgGenerateStairs, params, center))
        return false;

    SetParams(params);
    localOffset = center;
    return true;
}

void CsgStairsBrush::SanitizeParameters() { CsgSanitizeStairsParams(params_); }

bool CsgStairsBrush::GenerateMesh(CsgShapeMesh& mesh) const { return CsgGenerateStairs(params_, mesh); }

} // namespace Urho3D
