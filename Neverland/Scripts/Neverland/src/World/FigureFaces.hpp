#pragma once

#include "World/ShapeFaces.hpp"

#include <vector>

namespace nl {

// The faces of a cell of a figure of many cells (World/Figures.hpp) — an arch, a gable, a vault,
// what is round, a dome —, as it stands. false — the cell is outside its figure: a plain block.
bool figureFaces(const Around &around, const Cell &cell, std::vector<Face> &faces);

// The faces of what dresses a wall and of the ornaments (Shape::Frame … Shape::CrossFinial), as
// the cell stands. false — the shape is none of them.
bool facadeFaces(const Around &around, const Cell &cell, std::vector<Face> &faces);

} // namespace nl
