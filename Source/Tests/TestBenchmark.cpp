// Copyright (c) 2025-2026 the rbfx project.
// This work is licensed under the terms of the MIT license.
// For a copy, see <https://opensource.org/licenses/MIT> or the accompanying LICENSE file.

// Benchmark baseline for the CSG boolean. The test case has the hidden tag [.benchmark].
// A normal test run skips it. Run it with:
//   Tests.CSG "[.benchmark]" --benchmark-samples 20
//
// Baseline: host omarchy, date 2026-10-26, commit b8c9f72, RelWithDebInfo build (-O2 -g -DNDEBUG), 20 samples.
// The build directory cmake-build/linux-gcc-x64-dll is the float mode.
// The build directory cmake-build/linux-gcc-x64-dll-double has -DCSG_EXACT_USE_DOUBLE=ON.
// Mean time for each call sequence:
//   case                                     float        double
//   operand build: box, sphere, rotated box  8.834 ms     8.683 ms
//   box-box union                            170.3 us     186.2 us
//   box-sphere difference                    4.862 ms     4.724 ms
//   rotated coplanar union                   540.4 us     445.9 us
//   union chain of 8 brushes                 1.453 ms     1.466 ms

#include "Urho3D/CSG/Csg.h"
#include "Urho3D/CSG/CsgBoolean.h"
#include "Urho3D/CSG/CsgSolid.h"

#include "TestGeometry.h"

#include <Urho3D/Math/Quaternion.h>

#include <catch2/catch_amalgamated.hpp>

#include <EASTL/algorithm.h>
#include <Urho3D/Math/Vector2.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace Urho3D;
using namespace Urho3D::CsgInternal;

namespace
{

using SolidPtr = SharedPtr<const CsgSolid>;

SolidPtr MakeSolid(ea::vector<CsgPolygon>&& polygons)
{
    return SolidPtr(CsgSolid::FromOperand(ea::move(polygons)));
}

SolidPtr MakeBox(const Vector3& center, unsigned shared, const Matrix3x4& transform = Matrix3x4::IDENTITY)
{
    return MakeSolid(MakeBoxPolygons(center, Vector3(1.0f, 1.0f, 1.0f), shared, transform));
}

CsgPolygon MakePolygon(ea::span<const Vector3> positions, unsigned shared)
{
    ea::vector<ModelVertex> vertices;
    for (const Vector3& position : positions)
    {
        ModelVertex vertex;
        vertex.SetPosition(position);
        vertices.push_back(vertex);
    }
    return CsgPolygon(ea::move(vertices), shared);
}

SolidPtr Run(const SolidPtr& a, const SolidPtr& b, CsgOperation operation)
{
    return Boolean(a, b, operation, CSG_DEFAULT_EPSILON);
}

} // namespace

TEST_CASE("benchmark: booleans", "[.benchmark]")
{
    // Case 1: two overlapping boxes.
    const auto boxA = MakeBox(Vector3::ZERO, 1);
    const auto boxB = MakeBox(Vector3(1.0f, 0.0f, 0.0f), 2);

    // Case 2: a box and a sphere. The sphere crosses the face x = 1 of the box.
    const auto sphere = MakeSolid(MakeSpherePolygons(Vector3(1.0f, 0.3f, 0.2f), 1.0f, 48, 96, 1));

    // Case 3: the sweep sample at axis (1 1 1) and angle 18.5 degrees. B shares a plane with A.
    const Quaternion world(18.5f, Vector3::ONE.Normalized());
    const Quaternion own(37.0f, Vector3(1.0f, 1.0f, 0.0f).Normalized());
    const Matrix3x4 worldTransform(Vector3::ZERO, world, 1.0f);
    const auto rotA = MakeBox(Vector3::ZERO, 1, worldTransform);
    const auto rotB = MakeBox(Vector3(1.0f, 0.0f, 0.0f), 2, worldTransform);
    const auto rotC = MakeBox(Vector3(0.5f, 1.0f, 0.3f), 3, Matrix3x4(Vector3::ZERO, world * own, 1.0f));

    // Case 4: a chain of 8 boxes. Each box overlaps the one before by half a unit.
    // Each box has 10 degrees more rotation about (1 1 0) than the one before.
    std::vector<SolidPtr> chain;
    for (unsigned i = 0; i < 8; ++i)
    {
        const Quaternion rotation(10.0f * static_cast<float>(i), Vector3(1.0f, 1.0f, 0.0f).Normalized());
        chain.push_back(MakeBox(Vector3(1.5f * static_cast<float>(i), 0.0f, 0.0f), i + 1,
            Matrix3x4(Vector3::ZERO, rotation, 1.0f)));
    }

    // Case 5: the operand build. FromOperand welds, repairs and snaps each operand. The other cases build their
    // operands before the timed part. The copies of the polygons are part of the time.
    const auto boxPolygons = MakeBoxPolygons(Vector3::ZERO, Vector3(1.0f, 1.0f, 1.0f), 1);
    const auto spherePolygons = MakeSpherePolygons(Vector3(1.0f, 0.3f, 0.2f), 1.0f, 48, 96, 1);
    const auto rotatedPolygons = MakeBoxPolygons(Vector3(0.5f, 1.0f, 0.3f), Vector3(1.0f, 1.0f, 1.0f), 3,
        Matrix3x4(Vector3::ZERO, world * own, 1.0f));

    // A regression to empty results must fail the test before the timed blocks.
    REQUIRE(Run(boxA, boxB, CsgOperation::Union)->FaceCount() > 0);
    REQUIRE(Run(boxA, sphere, CsgOperation::DifferenceAB)->FaceCount() > 0);
    {
        const auto ab = Run(rotA, rotB, CsgOperation::Union);
        REQUIRE(ab->FaceCount() > 0);
        REQUIRE(Run(ab, rotC, CsgOperation::Union)->FaceCount() > 0);
    }
    {
        SolidPtr result = chain[0];
        for (unsigned i = 1; i < chain.size(); ++i)
            result = Run(result, chain[i], CsgOperation::Union);
        REQUIRE(result->FaceCount() > 0);
    }
    for (const auto* polygons : {&boxPolygons, &spherePolygons, &rotatedPolygons})
        REQUIRE(CsgSolid::FromOperand(ea::vector<CsgPolygon>(*polygons))->FaceCount() > 0);

    BENCHMARK("operand build: box, sphere, rotated box")
    {
        unsigned faces = 0;
        for (const auto* polygons : {&boxPolygons, &spherePolygons, &rotatedPolygons})
            faces += CsgSolid::FromOperand(ea::vector<CsgPolygon>(*polygons))->FaceCount();
        return faces;
    };

    BENCHMARK("box-box union")
    {
        return Run(boxA, boxB, CsgOperation::Union);
    };

    BENCHMARK("box-sphere difference")
    {
        return Run(boxA, sphere, CsgOperation::DifferenceAB);
    };

    BENCHMARK("rotated coplanar union")
    {
        const auto ab = Run(rotA, rotB, CsgOperation::Union);
        return Run(ab, rotC, CsgOperation::Union);
    };

    BENCHMARK("union chain of 8 brushes")
    {
        SolidPtr result = chain[0];
        for (unsigned i = 1; i < chain.size(); ++i)
            result = Run(result, chain[i], CsgOperation::Union);
        return result;
    };
}

// Timing of two bad cases of RBFX-22 and RBFX-23. The test prints the times. The assertions do not use time.
// Run it with: Tests.CSG "[.perf]"
TEST_CASE("perf: cylinder cut and T-junction run", "[.perf]")
{
    const auto timeMs = [](auto&& function)
    {
        const auto start = std::chrono::steady_clock::now();
        function();
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    };

    // A cylinder with 4096 sides cuts two faces of a box. Each cut face has a cycle of 4096 ids.
    const unsigned sides = 4096;
    ea::vector<CsgPolygon> cylinder;
    {
        const float radius = 0.5f;
        const auto ring = [&](unsigned i, float z)
        {
            const float a = 2.0f * M_PI * static_cast<float>(i % sides) / static_cast<float>(sides);
            return Vector3(radius * std::cos(a), radius * std::sin(a), z);
        };
        ea::vector<Vector3> top, bottom;
        for (unsigned i = 0; i < sides; ++i)
        {
            top.push_back(ring(i, 2.0f));
            bottom.push_back(ring(sides - i, -2.0f));
            const Vector3 quad[4] = {ring(i, -2.0f), ring(i + 1, -2.0f), ring(i + 1, 2.0f), ring(i, 2.0f)};
            cylinder.push_back(MakePolygon(quad, 2));
        }
        cylinder.push_back(MakePolygon(top, 2));
        cylinder.push_back(MakePolygon(bottom, 2));
    }
    const auto box = MakeBox(Vector3::ZERO, 1);
    const auto cylinderSolid = MakeSolid(ea::move(cylinder));
    SolidPtr cut;
    const double cylinderMs = timeMs([&] { cut = Run(box, cylinderSolid, CsgOperation::DifferenceAB); });
    REQUIRE(cut->FaceCount() > 0);
    printf("PERF cylinder4096 difference: %.2f ms, faces %u\n", cylinderMs, cut->FaceCount());

    // A comb prism crosses an edge of the box face z = 1 at 2000 points. The chain of a triangle has 2000 ids.
    ea::vector<CsgPolygon> comb;
    {
        const unsigned zigzag = 2000;
        ea::vector<Vector2> outline;
        for (unsigned i = 0; i < zigzag; ++i)
            outline.emplace_back(-0.9f + 1.8f * static_cast<float>(i) / static_cast<float>(zigzag - 1), i % 2 ? 1.2f : 0.8f);
        outline.emplace_back(0.9f, 2.0f);
        outline.emplace_back(-0.9f, 2.0f);
        ea::vector<Vector3> top, bottom;
        for (unsigned i = 0; i < outline.size(); ++i)
        {
            const Vector2 a = outline[i];
            const Vector2 b = outline[(i + 1) % outline.size()];
            top.push_back(Vector3(a.x_, a.y_, 1.5f));
            bottom.push_back(Vector3(a.x_, a.y_, 0.5f));
            const Vector3 quad[4] = {
                Vector3(a.x_, a.y_, 0.5f), Vector3(b.x_, b.y_, 0.5f), Vector3(b.x_, b.y_, 1.5f), Vector3(a.x_, a.y_, 1.5f)};
            comb.push_back(MakePolygon(quad, 3));
        }
        ea::reverse(bottom.begin(), bottom.end());
        comb.push_back(MakePolygon(top, 3));
        comb.push_back(MakePolygon(bottom, 3));
    }
    SolidPtr combSolid;
    printf("PERF comb operand build: %.2f ms\n", timeMs([&] { combSolid = MakeSolid(ea::move(comb)); }));
    SolidPtr combCut;
    const double combMs = timeMs([&] { combCut = Run(box, combSolid, CsgOperation::DifferenceAB); });
    REQUIRE(combCut->FaceCount() > 0);
    printf("PERF comb 2000 difference: %.2f ms, faces %u\n", combMs, combCut->FaceCount());

    // A box face with 500 extra corners on one straight edge.
    ea::vector<CsgPolygon> polygons = MakeBoxPolygons(Vector3::ZERO, Vector3(1.0f, 1.0f, 1.0f), 1);
    {
        ea::vector<Vector3> positions;
        positions.push_back(Vector3(-1.0f, -1.0f, 1.0f));
        for (unsigned i = 1; i <= 500; ++i)
            positions.push_back(Vector3(-1.0f + 2.0f * static_cast<float>(i) / 501.0f, -1.0f, 1.0f));
        positions.push_back(Vector3(1.0f, -1.0f, 1.0f));
        positions.push_back(Vector3(1.0f, 1.0f, 1.0f));
        positions.push_back(Vector3(-1.0f, 1.0f, 1.0f));
        polygons[0] = MakePolygon(positions, 1);
    }
    SolidPtr junction;
    const double junctionMs = timeMs([&] { junction = MakeSolid(ea::move(polygons)); });
    REQUIRE(junction->FaceCount() > 0);
    printf("PERF T-junction run 500: %.2f ms, faces %u\n", junctionMs, junction->FaceCount());
}
