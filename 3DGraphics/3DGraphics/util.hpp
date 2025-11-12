#pragma once

#include <random>
#include <vector>
#include <glm/glm.hpp>

constexpr int width = 1280;
constexpr int height = 720;
constexpr int objCount = 33;

static std::vector<glm::vec3> positions;
static std::vector<glm::vec3> colors;
static std::vector<glm::vec3> icoPositions;
static std::vector<glm::vec3> icoColors;

inline void buildPosData()
{
    if (positions.empty())
    {
        std::mt19937 rng(12345);
        std::uniform_real_distribution<float> x(-2.0f, 2.0f);
        std::uniform_real_distribution<float> y(-1.5f, 1.5f);
        std::uniform_real_distribution<float> z(-3.0f, 1.0f);
        positions.resize(objCount);
        for (auto& p : positions)
            p = glm::vec3(x(rng), y(rng), z(rng));
    }
    if (icoPositions.empty())
    {
        std::mt19937 rng(54321);
        std::uniform_real_distribution<float> x(-2.0f, 2.0f);
        std::uniform_real_distribution<float> y(-1.5f, 1.5f);
        std::uniform_real_distribution<float> z(-3.0f, 1.0f);
        icoPositions.resize(objCount);
        for (auto& p : icoPositions)
            p = glm::vec3(x(rng), y(rng), z(rng));
    }
}

inline void buildColorData()
{
    if (colors.empty())
    {
        std::mt19937 rng(24);
        std::uniform_real_distribution<float> dist(0.2f, 1.0f);
        colors.resize(objCount);
        for (auto& c : colors)
            c = glm::vec3(dist(rng), dist(rng), dist(rng));
    }
    if (icoColors.empty())
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(0.2f, 1.0f);
        icoColors.resize(objCount);
        for (auto& c : icoColors)
            c = glm::vec3(dist(rng), dist(rng), dist(rng));
    }
}

