#pragma once

#include "Utility.h"
#include "Config.h"

// Generates all possible location of a sound source in a 3D space.
namespace Scanner{
    
    using GridT = Utility::_3D<float, Config::Beamform::resY, Config::Beamform::resX, 3>;

    namespace{
        
        constexpr Scanner::GridT generate_grid() {
            Scanner::GridT grid{};
            
            // Only capture sound source within the camera fov.
            float scale = Config::Beamform::sourceDistanceM / Config::Camera::focalPix;
            float width_half = Config::Camera::widthPx/2.0f;
            float height_half = Config::Camera::heightPx/2.0f;

            for(size_t y = 0; y < grid.size(); y++){
                for(size_t x = 0; x < grid[0].size(); x++){
                    
                    float x_norm = 1.0f * x / (grid[0].size()-1);
                    float y_norm = 1.0f * y / (grid.size()-1);
                    
                    // Calculate the coordinate, given that the sound source is at a fixed distance from the camera.
                    grid[y][x][0] =  scale * ((1.0f - x_norm) * (-width_half) +  (x_norm) * (width_half));
                    grid[y][x][1] =  scale * ((1.0f - y_norm) * (-height_half) +  (y_norm) * (height_half));
                    grid[y][x][2] = Config::Beamform::sourceDistanceM;
                    

                    if constexpr(Config::Beamform::mirrorHorizontal){
                        grid[y][x][1] *= -1;
                    }
                        
                    if constexpr(Config::Beamform::mirrorVertical){
                        grid[y][x][0] *= -1;
                    }
                }
            }

            return grid;
        }
    }
    

    inline constexpr GridT grid = generate_grid();
    inline constexpr float x = grid[0][0][0];

}