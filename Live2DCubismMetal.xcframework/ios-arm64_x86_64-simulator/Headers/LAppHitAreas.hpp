#pragma once

#include <ICubismModelSetting.hpp>
#include <Model/CubismModel.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>

// Cubism triangle indices are stable for the lifetime of a model. Vertex positions deform every frame.
class LAppHitAreas
{
    struct Point { float x, y; };
    using Edge = std::pair<unsigned short, unsigned short>;
    using VertexData = std::array<float, 4>;
    struct Area
    {
        int drawable;
        std::string name;
        std::vector<Edge> boundary;
        VertexData color;
    };
    std::vector<VertexData> vertices;
    std::vector<Area> areas;
    std::array<float, 16> mvp{};
    bool ready = false;

    Point Project(const float* xy, int i) const
    {
        const float x = xy[2*i], y = xy[2*i+1];
        return {mvp[0]*x + mvp[4]*y + mvp[12], mvp[1]*x + mvp[5]*y + mvp[13]};
    }

    static VertexData OutlineColor(size_t index)
    {
        static const VertexData palette[] = {
            {0.16f, 0.87f, 0.76f, 1}, {1, 0.64f, 0.32f, 1}, {0.62f, 0.52f, 1, 1},
            {0.28f, 0.72f, 1, 1}, {1, 0.48f, 0.65f, 1}, {0.83f, 0.89f, 0.38f, 1}
        };
        if (index < sizeof(palette) / sizeof(palette[0])) return palette[index];
        const double hue = index * 2.39996323; // golden angle
        return {static_cast<float>(0.65 + 0.32 * cos(hue)),
                static_cast<float>(0.65 + 0.32 * cos(hue - 2.0943951)),
                static_cast<float>(0.65 + 0.32 * cos(hue + 2.0943951)), 1};
    }

    static float Cross(Point a, Point b, Point p)
    {
        return (b.x-a.x)*(p.y-a.y) - (b.y-a.y)*(p.x-a.x);
    }

public:
    using Vertex = VertexData;
    void Build(Csm::CubismModel& model, Csm::ICubismModelSetting& setting)
    {
        areas.clear();
        ready = false;
        for (int i = 0; i < setting.GetHitAreasCount(); ++i)
        {
            const int d = model.GetDrawableIndex(setting.GetHitAreaId(i));
            if (d < 0) continue;
            Area area{d, setting.GetHitAreaName(i), {}, OutlineColor(i)};
            const auto* indices = model.GetDrawableVertexIndices(d);
            std::map<Edge, int> usage;
            for (int j = 0; j+2 < model.GetDrawableVertexIndexCount(d); j += 3)
                for (int k = 0; k < 3; ++k)
                    ++usage[std::minmax(indices[j+k], indices[j+(k+1)%3])];
            for (const auto& edge : usage)
                if (edge.second == 1) area.boundary.push_back(edge.first);
            areas.push_back(std::move(area));
        }
    }

    void SetTransform(const float* matrix)
    {
        std::copy_n(matrix, mvp.size(), mvp.begin());
        ready = true;
    }

    const char* Find(const Csm::CubismModel& model, float x, float y) const
    {
        if (!ready) return nullptr;
        for (const auto& area : areas)
        {
            const auto* xy = model.GetDrawableVertices(area.drawable);
            const auto* idx = model.GetDrawableVertexIndices(area.drawable);
            for (int j = 0; j+2 < model.GetDrawableVertexIndexCount(area.drawable); j += 3)
            {
                Point a = Project(xy, idx[j]), b = Project(xy, idx[j+1]), c = Project(xy, idx[j+2]);
                if (std::abs(Cross(a,b,c)) < 1e-9f) continue;
                float u = Cross(a,b,{x,y}), v = Cross(b,c,{x,y}), w = Cross(c,a,{x,y});
                if ((u>=0 && v>=0 && w>=0) || (u<=0 && v<=0 && w<=0)) return area.name.c_str();
            }
        }
        return nullptr;
    }

    template<class Draw>
    void DrawOutlines(const Csm::CubismModel& model, float width, float height, Draw draw)
    {
        if (!ready || width <= 0 || height <= 0) return;
        const float thickness = std::max(2.0f, std::min(width,height)*0.0025f);
        for (const auto& area : areas)
        {
            const float* xy = model.GetDrawableVertices(area.drawable);
            vertices.clear();
            vertices.reserve(area.boundary.size()*6);
            for (const auto& edge : area.boundary)
            {
                const Point a = Project(xy, edge.first), b = Project(xy, edge.second);
                const float dx = (b.x-a.x)*width, dy = (b.y-a.y)*height;
                const float len = std::hypot(dx,dy);
                if (len < 1e-5f) continue;
                const float nx = -dy/len*thickness/width, ny = dx/len*thickness/height;
                Vertex p{a.x+nx,a.y+ny,0,1}, q{a.x-nx,a.y-ny,0,1};
                Vertex r{b.x+nx,b.y+ny,0,1}, s{b.x-nx,b.y-ny,0,1};
                vertices.insert(vertices.end(), {p,q,r,r,q,s});
            }
            if (!vertices.empty()) draw(vertices, area.color);
        }
    }
};
