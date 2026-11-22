// Copyright (c) 2025-2026 the rbfx project.
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT> or the accompanying LICENSE file.

#include "Urho3D/CSG/CsgPolygon.h"

#include <Urho3D/Math/MathDefs.h>

#include <EASTL/algorithm.h>

namespace Urho3D
{

namespace
{

void FlipModelVertex(ModelVertex& v)
{
    v.normal_ = -v.normal_;
    v.tangent_ = Vector4(-v.tangent_.x_, -v.tangent_.y_, -v.tangent_.z_, v.tangent_.w_);
    if (v.HasBinormal())
        v.binormal_ = -v.binormal_;
}

} // namespace

CsgPolygon::CsgPolygon() = default;

CsgPolygon::CsgPolygon(ea::vector<ModelVertex>&& verts, unsigned sharedKey, unsigned source)
    : vertices_(ea::move(verts))
    , shared_(sharedKey)
    , source_(source)
{
    if (vertices_.size() >= 3)
    {
        // The Newell normal uses all vertices. It stays valid when the first vertices are collinear.
        Vector3 normal;
        for (unsigned i = 0; i < vertices_.size(); ++i)
        {
            const Vector3 a = vertices_[i].GetPosition();
            const Vector3 b = vertices_[(i + 1) % vertices_.size()].GetPosition();
            normal += a.CrossProduct(b);
        }
        plane_ = Plane(normal, vertices_[0].GetPosition());
    }
}

CsgPolygon::CsgPolygon(CsgPolygon&&) = default;
CsgPolygon& CsgPolygon::operator=(CsgPolygon&&) = default;

CsgPolygon::CsgPolygon(const CsgPolygon&) = default;
CsgPolygon& CsgPolygon::operator=(const CsgPolygon&) = default;

void CsgPolygon::Flip()
{
    ea::reverse(vertices_.begin(), vertices_.end());
    for (auto& v : vertices_)
        FlipModelVertex(v);
    plane_.normal_ = -plane_.normal_;
    plane_.d_ = -plane_.d_;
}

} // namespace Urho3D
