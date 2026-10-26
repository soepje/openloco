#ifndef OPENLOCO_BUILDING_H
#define OPENLOCO_BUILDING_H

#include "entity.h"
#include "rect.h"
#include <cstdint>

// size: 0x10c
class Building : public ImageEntity {
public:
    Points tile = {0, 0}; // 88

    uint8_t max_resident_count = 0; // 8c
    uint8_t resident_count = 0; // 8d
    uint8_t employee_count = 0; // 8e

    Entity* residents[5] = {}; // 90
    Entity* employees[5] = {}; // a4

    uint32_t field_b8 = 0; // b8
    uint32_t field_bc = 0; // bc

    // used for pathfinding minifigs
    Entity* path_neighbors[4] = {}; // c4
    int32_t field_c4[9] = {0, 0, 0, 0, -1}; // d4

    // used for pathfinding cars
    Entity* road_neighbors[4] = {}; // e8
    int32_t field_e8[9] = {0, 0, 0, 0, -1}; // f8

    explicit Building(uint32_t asset_id);

    virtual Entity* AddMinifig(int32_t resource_id); // 3c
    virtual void UnkTileEntity1(); // 40
    virtual bool UnkTileEntity2(); // 44
    virtual void UpdateClosedFrameset() { /* TODO selects the closed frameset when time outside shifts */  }; // 48

    bool GetRoamingDestination(Rect& dest);
    Point* GetEntryExit(Point* point, uint32_t direction);
};

#endif //OPENLOCO_BUILDING_H
