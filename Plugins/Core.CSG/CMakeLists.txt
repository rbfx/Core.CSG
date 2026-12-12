# Copyright (c) 2025-2026 the rbfx project.
# This work is licensed under the terms of the MIT license.
# For a copy, see <https://opensource.org/licenses/MIT> or the accompanying LICENSE file.

set (TARGET_NAME ${PROJECT_NAME})

# The CSG sources without the plugin entry point. The tests reuse this list.
set (CSG_CPP_FILES
    Csg.cpp
    CsgBoxBrush.cpp
    CsgBrush.cpp
    CsgBoolean.cpp
    CsgPolygon.cpp
    CsgSolid.cpp
    CsgCommon.cpp
    CsgComponent.cpp
    CsgCorefine.cpp
    CsgExact.cpp
    CsgExpansion.cpp
    CsgFaceBvh.cpp
    CsgProceduralBrush.cpp
    CsgRoot.cpp
    CsgShapes.cpp
    CsgSphereBrush.cpp
    CsgCylinderBrush.cpp
    CsgTriangulation.cpp
    CsgRingBrush.cpp
    CsgWedgeBrush.cpp
    CsgStairsBrush.cpp
    CsgArchBrush.cpp
)
set (CSG_SOURCE_FILES ${CSG_CPP_FILES})
list (TRANSFORM CSG_SOURCE_FILES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/)
set (CSG_SOURCE_FILES ${CSG_SOURCE_FILES} PARENT_SCOPE)

set (SOURCE_FILES
    _Plugin.cpp
    _Plugin.h
    Csg.h
    CsgBoolean.h
    CsgBoxBrush.h
    CsgSphereBrush.h
    CsgCylinderBrush.h
    CsgRingBrush.h
    CsgWedgeBrush.h
    CsgStairsBrush.h
    CsgArchBrush.h
    CsgBrush.h
    CsgPolygon.h
    CsgSolid.h
    CsgCommon.h
    CsgComponent.h
    CsgOperationColor.h
    CsgCorefine.h
    CsgExact.h
    CsgFlatMap.h
    CsgExactFilter.h
    CsgExpansion.h
    CsgFaceBvh.h
    CsgProceduralBrush.h
    CsgRoot.h
    CsgRootInternal.h
    CsgRootProtocol.h
    CsgShapes.h
    CsgSimd.h
    CsgTriangulation.h
    ${CSG_CPP_FILES}
)

add_plugin (${TARGET_NAME} "${SOURCE_FILES}")

target_include_directories (${TARGET_NAME} PUBLIC $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/Plugins>)
target_compile_features (${TARGET_NAME} PUBLIC cxx_std_17)
target_link_libraries (${TARGET_NAME} PUBLIC Urho3D)
target_compile_options (${TARGET_NAME} PRIVATE ${CSG_STRICT_FP_OPTIONS} ${CSG_WARNING_OPTIONS})
if (CSG_EXACT_USE_DOUBLE)
    target_compile_definitions (${TARGET_NAME} PRIVATE CSG_EXACT_USE_DOUBLE=1)
endif ()
