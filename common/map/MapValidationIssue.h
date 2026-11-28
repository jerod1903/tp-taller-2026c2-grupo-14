#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "common/map/MapDefinition.h"

namespace stardew::maps {

enum class MapIssueCode {
    MissingFormatVersion,
    UnsupportedFormatVersion,
    MissingMapName,
    EmptyAreaId,
    DuplicateAreaId,
    MissingAreaType,
    InvalidAreaDimensions,
    TileGridHeightMismatch,
    TileGridWidthMismatch,
    MissingAreaLevelNumber,
    UnexpectedAreaLevelNumber,
    DuplicateLevelNumber,
    AreaCountMismatch,
    MissingRequiredLevelNumber,
    EmptyElementId,
    DuplicateElementId,
    MissingElementType,
    MissingElementLayer,
    UnknownElementArea,
    InvalidElementDimensions,
    ElementOutsideAreaBounds,
    EmptyTransitionId,
    DuplicateTransitionId,
    UnknownTransitionSourceArea,
    UnknownTransitionTargetArea,
    UnknownTransitionTriggerElement,
    TriggerNotInSourceArea,
    InvalidTransitionTrigger,
    TransitionArrivalOutsideArea,
    AreaWithoutOutgoingTransition,
    MissingRequiredTransition,
    StructureOverlap,
    MissingRequiredElement,
    RequiredElementWrongLayer,
    BlockedDoor,
    SpriteOutsideArea,
    AreasOverlap,
    ElementInWrongArea,
    WrongElementSize,
    TooManyElements,
    TileInWrongArea,
};

// El nombre de cada código, para mostrarlo en el editor
inline constexpr std::pair<MapIssueCode, std::string_view> ISSUE_NAMES[] = {
        {MapIssueCode::MissingFormatVersion, "MissingFormatVersion"},
        {MapIssueCode::UnsupportedFormatVersion, "UnsupportedFormatVersion"},
        {MapIssueCode::MissingMapName, "MissingMapName"},
        {MapIssueCode::EmptyAreaId, "EmptyAreaId"},
        {MapIssueCode::DuplicateAreaId, "DuplicateAreaId"},
        {MapIssueCode::MissingAreaType, "MissingAreaType"},
        {MapIssueCode::InvalidAreaDimensions, "InvalidAreaDimensions"},
        {MapIssueCode::TileGridHeightMismatch, "TileGridHeightMismatch"},
        {MapIssueCode::TileGridWidthMismatch, "TileGridWidthMismatch"},
        {MapIssueCode::MissingAreaLevelNumber, "MissingAreaLevelNumber"},
        {MapIssueCode::UnexpectedAreaLevelNumber, "UnexpectedAreaLevelNumber"},
        {MapIssueCode::DuplicateLevelNumber, "DuplicateLevelNumber"},
        {MapIssueCode::AreaCountMismatch, "AreaCountMismatch"},
        {MapIssueCode::MissingRequiredLevelNumber, "MissingRequiredLevelNumber"},
        {MapIssueCode::EmptyElementId, "EmptyElementId"},
        {MapIssueCode::DuplicateElementId, "DuplicateElementId"},
        {MapIssueCode::MissingElementType, "MissingElementType"},
        {MapIssueCode::MissingElementLayer, "MissingElementLayer"},
        {MapIssueCode::UnknownElementArea, "UnknownElementArea"},
        {MapIssueCode::InvalidElementDimensions, "InvalidElementDimensions"},
        {MapIssueCode::ElementOutsideAreaBounds, "ElementOutsideAreaBounds"},
        {MapIssueCode::EmptyTransitionId, "EmptyTransitionId"},
        {MapIssueCode::DuplicateTransitionId, "DuplicateTransitionId"},
        {MapIssueCode::UnknownTransitionSourceArea, "UnknownTransitionSourceArea"},
        {MapIssueCode::UnknownTransitionTargetArea, "UnknownTransitionTargetArea"},
        {MapIssueCode::UnknownTransitionTriggerElement, "UnknownTransitionTriggerElement"},
        {MapIssueCode::TriggerNotInSourceArea, "TriggerNotInSourceArea"},
        {MapIssueCode::InvalidTransitionTrigger, "InvalidTransitionTrigger"},
        {MapIssueCode::TransitionArrivalOutsideArea, "TransitionArrivalOutsideArea"},
        {MapIssueCode::AreaWithoutOutgoingTransition, "AreaWithoutOutgoingTransition"},
        {MapIssueCode::MissingRequiredTransition, "MissingRequiredTransition"},
        {MapIssueCode::StructureOverlap, "StructureOverlap"},
        {MapIssueCode::MissingRequiredElement, "MissingRequiredElement"},
        {MapIssueCode::RequiredElementWrongLayer, "RequiredElementWrongLayer"},
        {MapIssueCode::BlockedDoor, "BlockedDoor"},
        {MapIssueCode::SpriteOutsideArea, "SpriteOutsideArea"},
        {MapIssueCode::AreasOverlap, "AreasOverlap"},
        {MapIssueCode::ElementInWrongArea, "ElementInWrongArea"},
        {MapIssueCode::WrongElementSize, "WrongElementSize"},
        {MapIssueCode::TooManyElements, "TooManyElements"},
        {MapIssueCode::TileInWrongArea, "TileInWrongArea"}};

inline std::string_view toString(MapIssueCode code) { return nameOf(ISSUE_NAMES, code); }

struct MapValidationIssue {
    MapIssueCode code{};
    std::optional<std::string> areaId = std::nullopt;
    std::optional<std::string> elementId = std::nullopt;
    std::optional<std::string> relatedElementId = std::nullopt;
    std::optional<std::string> transitionId = std::nullopt;
    std::optional<AreaType> areaType = std::nullopt;
    std::optional<AreaType> targetAreaType = std::nullopt;
    std::optional<ElementType> elementType = std::nullopt;
    std::optional<ElementLayer> expectedLayer = std::nullopt;
    std::optional<ElementLayer> actualLayer = std::nullopt;
    std::optional<int> levelNumber = std::nullopt;
    std::optional<int> targetLevel = std::nullopt;
    std::optional<int> expected = std::nullopt;
    std::optional<int> actual = std::nullopt;
    std::optional<int> x = std::nullopt;
    std::optional<int> y = std::nullopt;
    std::optional<std::string> relatedAreaId = std::nullopt;

    bool operator==(const MapValidationIssue&) const = default;
};

}  // namespace stardew::maps
