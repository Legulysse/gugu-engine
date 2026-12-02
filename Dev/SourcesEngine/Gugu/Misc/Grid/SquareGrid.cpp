////////////////////////////////////////////////////////////////
// Header

#include "Gugu/Common.h"
#include "Gugu/Misc/Grid/SquareGrid.h"

////////////////////////////////////////////////////////////////
// Includes

#include "Gugu/System/Container.h"
#include "Gugu/Math/MathUtility.h"

#include <array>
#include <assert.h>

////////////////////////////////////////////////////////////////
// File Implementation

namespace gugu {

SquareGrid::SquareGrid()
    : m_width(0)
    , m_height(0)
    , m_eightSides(true)
    , m_cellWidth(0.f)
    , m_cellHeight(0.f)
{
}

SquareGrid::~SquareGrid()
{
}

void SquareGrid::InitSquareGrid(int _iWidth, int _iHeight, float _fCellWidth, float _fCellHeight, bool eightSides)
{
    m_width = _iWidth;
    m_height = _iHeight;
    m_eightSides = eightSides;

    m_cellWidth = _fCellWidth;
    m_cellHeight = _fCellHeight;
}

Vector2i SquareGrid::CoordsFromIndex(size_t i) const
{
    return Vector2i((int)i % m_width, (int)i / m_width);
}

size_t SquareGrid::IndexFromCoords(int x, int y) const
{
    return IndexFromCoords(Vector2i(x, y));
}

size_t SquareGrid::IndexFromCoords(const gugu::Vector2i& coords) const
{
    return coords.x + coords.y * m_width;
}

size_t SquareGrid::TryGetIndexFromCoords(const gugu::Vector2i& coords) const
{
    if (coords.x < 0 || coords.x >= m_width || coords.y < 0 || coords.y >= m_height)
        return system::InvalidIndex;

    return IndexFromCoords(coords);
}

Vector2f SquareGrid::GetCellPosition(const Vector2i& coords) const
{
    return Vector2f(coords.x * m_cellWidth, coords.y * m_cellHeight);
}

Vector2f SquareGrid::GetCellCenter(const Vector2i& coords) const
{
    return Vector2f(m_cellWidth * 0.5f + coords.x * m_cellWidth, m_cellHeight * 0.5f + coords.y * m_cellHeight);
}

bool SquareGrid::PickCoords(const Vector2f& position, Vector2i& pickedCoords) const
{
    if (m_width <= 0 || m_height <= 0 || m_cellWidth <= 0.f || m_cellHeight <= 0.f)
    {
        assert(false);  // Invalid cell dimensions.

        pickedCoords = Vector2::Zero_i;
        return false;
    }

    pickedCoords.x = RoundFloorInt(position.x / m_cellWidth);
    pickedCoords.y = RoundFloorInt(position.y / m_cellHeight);

    return (pickedCoords.x >= 0 && pickedCoords.x < m_width
        && pickedCoords.y >= 0 && pickedCoords.y < m_height);
}

bool SquareGrid::PickCoordsClamped(const Vector2f& position, Vector2i& pickedCoords) const
{
    if (!PickCoords(position, pickedCoords))
    {
        pickedCoords.x = Clamp(pickedCoords.x, 0, m_width - 1);
        pickedCoords.y = Clamp(pickedCoords.y, 0, m_height - 1);
        return false;
    }

    return true;
}

void SquareGrid::GetNeighbours(const Vector2i& coords, std::vector<Vector2i>& neighbours) const
{
    GetNeighbours(coords, neighbours, m_eightSides);
}

void SquareGrid::GetNeighbours(const Vector2i& coords, std::vector<Vector2i>& neighbours, bool eightSides) const
{
    static const std::array<Vector2i, 12> neighbourDirections = {
        // Four sides.
        Vector2i(-1, 0),
        Vector2i(0, -1),
        Vector2i(1, 0),
        Vector2i(0, 1),

        // Eight sides.
        Vector2i(-1, 0),
        Vector2i(-1, -1),
        Vector2i(0, -1),
        Vector2i(1, -1),
        Vector2i(1, 0),
        Vector2i(1, 1),
        Vector2i(0, 1),
        Vector2i(-1, 1),
    };

    size_t from = eightSides ? 4 : 0;
    size_t to = eightSides ? 12 : 4;
    for (size_t i = from; i < to; ++i)
    {
        Vector2i neighbour = coords + neighbourDirections[i];

        if (neighbour.x >= 0 && neighbour.x < m_width
            && neighbour.y >= 0 && neighbour.y < m_height)
        {
            neighbours.push_back(neighbour);
        }
    }
}

int SquareGrid::GetWidth() const
{
    return m_width;
}

int SquareGrid::GetHeight() const
{
    return m_height;
}

int SquareGrid::GetCellCount() const
{
    return m_width * m_height;
}

Vector2f SquareGrid::GetGridSize() const
{
    return Vector2f(m_width * m_cellWidth, m_height * m_cellHeight);
}

float SquareGrid::GetCellWidth() const
{
    return m_cellWidth;
}

float SquareGrid::GetCellHeight() const
{
    return m_cellHeight;
}

Vector2f SquareGrid::GetCellSize() const
{
    return Vector2f(m_cellWidth, m_cellHeight);
}

}   // namespace gugu
