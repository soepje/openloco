#include <cmath>
#include <cstdint>

#include "asset.h"

#include "train_car.h"
#include "globals.h"
#include "rect.h"
#include "track.h"
#include "train_bogie.h"
#include "train.h"
#include "tunnel.h"

TrainCar::TrainCar(uint32_t resource_id_, TrainCarType train_type_, bool tunnel) : ImageEntity(resource_id_, -1, 0, 0) {
    bogie_front = nullptr;
    bogie_back = nullptr;
    train = nullptr;
    resource_id = resource_id_;
    if (ok) {
        train_car_type = train_type_;
        bogie_front = new TrainBogie(tunnel);
        bogie_back = new TrainBogie(tunnel);
        rotation = 0;
        field_43a = 0;
        field_43c = 0;
        if (tunnel) {
            depot_state = 0;
            tunnel_state = 2;
        } else {
            depot_state = 2;
            tunnel_state = 0;
        }
        z = 0;
        SetRect(view, 0, 0, 0, 0);
        SetFrame(rotation, true);
        field_424 = 0;
        visible = false;
    }
}

TrainCarType TrainCar::GetTrainCarType(int32_t resource_id) {
    switch(resource_id) {
    case 0x1804:
    case 0x1806:
    case 0x1808:
      return TrainCarType::ENGINE;
    case 0x1866:
    case 0x1868:
    case 0x186a:
      return TrainCarType::PASSENGER;
    case 0x186c:
    case 0x186e:
      return TrainCarType::FREIGHT;
    case 0x1870:
    case 0x1871:
      return TrainCarType::MAIL;
    default:
      return TrainCarType::INVALID;
    }
}

bool TrainCar::SetAsset(uint32_t resource_id_, int32_t frame_set) {
    resource_id = resource_id_;
    if (ImageEntity::SetAsset(resource_id_, frame_set, false)) {
        train_car_type = GetTrainCarType(resource_id);
        return true;
    }
    return false;
}

void TrainCar::Update(Train* train) {
    TrainBogie* forward_bogie  = (train->direction == 0) ? bogie_front : bogie_back;
    Track* old_track = forward_bogie->track;

    bool moved = false;

    if (bogie_front->track && bogie_back->track) {
        if (bogie_front->track->track_type == TrackType::BRIDGE && bogie_back->track->track_type == TrackType::BRIDGE && bogie_front->track == bogie_back->track) {
            train->on_bridge = true;
            TrackAsset* track_asset = dynamic_cast<TrackAsset*>(bogie_front->track->asset);
            if (track_asset->track_type == TrackAssetType::BRIDGE_HORIZONTAL) {
                moved = MoveBridge(train);
            } else if (bogie_front->track->view.bottom - 32 < bogie_front->y || bogie_back->track->view.bottom - 32 < bogie_back->y || bogie_front->track != bogie_back->track) {
                z = 0;
                moved = false;
            } else {
                z = 1;
                moved = false;
            }
        } else {
            z = 0;
            train->IsOnBridge();
        }
    }

    if (!moved) {
        bool front_moved = bogie_front->Move(train, this);
        bool back_moved = bogie_back->Move(train, this);

        if (front_moved || back_moved) {
            WORLD.MarkDirty(view);
            UpdateRotation();
            SetFrame(rotation, true);
            UpdatePosition();
        }

        if (train->tunnel_state != 0) {
            if (tunnel_state == 0) {
                if (train->tunnel_state == 4) {
                    UpdateTunnelExit(train);
                }
            } else if (tunnel_state == 1) {
                if (train->direction == 0 && bogie_back->tunnel_state == 2) {
                    UpdateTunnelEnter(train);
                } else if (train->direction == 1 && bogie_front->tunnel_state == 2) {
                    UpdateTunnelEnter(train);
                }
            } else if (tunnel_state == 4) {
                UpdateTunnelExit(train);
            }
        }

        if (train->depot_state != 0) {
            UpdateDepot(train);
        }
    }

    if (old_track) {
        TrackAsset* track_asset = dynamic_cast<TrackAsset*>(old_track->asset);
        if (track_asset && track_asset->IsTunnel()) {
            Track* another_track = train->direction == 0 ? train->cars[train->last_car]->bogie_back->track : train->cars[0]->bogie_front->track;
            TrackAsset* another_track_asset = dynamic_cast<TrackAsset*>(another_track->asset);
           if (another_track_asset && !another_track_asset->IsTunnel()) {
               Tunnel* tunnel = dynamic_cast<Tunnel*>(old_track);
               if (tunnel->field_11c == 1) {
                   tunnel->field_11c = 0;
               }
           }
        }
    }
}

bool TrainCar::UpdateTunnelEnter(Train *train) {
    // TODO
    return false;
}

bool TrainCar::UpdateTunnelExit(Train *train) {
    // TODO
    return false;
}

void TrainCar::UpdateDepot(Train* train) {
    if (train->depot_state != 0) {
        if (train->depot_state == 1) {
            if (train->direction == 0 && bogie_back->depot_state == 1) {
                UpdateDepotEnterVisibility(train);
                return;
            }
            if (train->direction == 1 && bogie_front->depot_state == 1) {
                UpdateDepotEnterVisibility(train);
                return;
            }
        } else {
            if (depot_state == 5) {
                UpdateDepotExitVisibility(train);
                return;
            }
            if (depot_state == 4 && bogie_front->depot_state == 0 && bogie_back->depot_state == 1) {
                depot_state = 0;
            }
        }
    }
}

void TrainCar::UpdatePosition() {
    TrainAsset* train_asset = dynamic_cast<TrainAsset*>(asset);

    view.left = bogie_front->x - train_asset->train_data[0][rotation][0];
    view.top = bogie_front->y - train_asset->train_data[0][rotation][1];
    view.right = view.left + asset->frame_width;
    view.bottom = view.top + asset->frame_height;

    SetViewPosition(view.left, view.top);
}

void TrainCar::UpdateRotation() {
    int32_t x1 = bogie_front->x;
    int32_t y1 = bogie_front->y;
    int32_t x2 = bogie_back->x;
    int32_t y2 = bogie_back->y;

    int32_t dx = x1 - x2;
    int32_t dy = y1 - y2;

    double degrees = std::atan2((double) dy, (double) -dx) * (180.0 / 3.14159265359);
    if (degrees < 0) {
        degrees += 360.0;
    }
    int32_t frame = std::round(degrees * (128.0 / 360.0));

    rotation = (frame == 128) ? 0 : frame;
}

bool TrainCar::UpdateDepotEnterVisibility(Train* train) {
    TrainBogie* forward_bogie  = (train->direction == 0) ? bogie_front : bogie_back;
    Track* track = forward_bogie->track;
    TrackAsset* track_asset = dynamic_cast<TrackAsset*>(track->asset);

    if (forward_bogie->depot_state == 1) {
        switch (track_asset->track_type) {
        case TrackAssetType::DEPOT_LEFT:
            if (view.right < (track->tile.x + track_asset->bitmap_occupancy_x - 1) * 16) {
                depot_state = 2;
            }
            break;
        case TrackAssetType::DEPOT_RIGHT:
            if (view.left > (track->tile.x + 1) * 16) {
                depot_state = 2;
            }
            break;
        case TrackAssetType::DEPOT_TOP:
            if (view.bottom < (track->tile.x + track_asset->bitmap_occupancy_y - 2) * 16) {
                depot_state = 2;
            }
            break;
        case TrackAssetType::DEPOT_BOTTOM:
            if (view.top > (track->tile.y + 1) * 16) {
                depot_state = 2;
            }
            break;
        default:
            break;
        }
    }

    if (depot_state == 2) {
        SetVisible(false);
    }

    return false;
}

bool TrainCar::UpdateDepotExitVisibility(Train* train) {
    TrainBogie* forward_bogie  = (train->direction == 0) ? bogie_front : bogie_back;
    Track* track = forward_bogie->track;
    TrackAsset* track_asset = dynamic_cast<TrackAsset*>(track->asset);

    switch (track_asset->track_type) {
    case TrackAssetType::DEPOT_LEFT:
        if (view.right >= (track->tile.x + track_asset->bitmap_occupancy_x - 1) * 16) {
            depot_state = 4;
            SetVisible(true);
        }
        break;
    case TrackAssetType::DEPOT_RIGHT:
        if (view.left < (track->tile.x + 1) * 16) {
            depot_state = 4;
            SetVisible(true);
        }
        break;
    case TrackAssetType::DEPOT_TOP:
        if (view.bottom > (track->tile.y + track_asset->bitmap_occupancy_y - 2) * 16) {
            depot_state = 4;
            SetVisible(true);
        }
        break;
    case TrackAssetType::DEPOT_BOTTOM:
        if (view.top < (track->tile.y + 1) * 16) {
            depot_state = 4;
            SetVisible(true);
        }
        break;
    default:
        break;
    }

    return false;
}

bool TrainCar::MoveBridge(Train* train) {
    // TODO
    return false;
}

bool TrainCar::ShouldDraw(int16_t x, int16_t y, int16_t z) {
    return this->z == z &&
        view.left <= x + 16 && x <= view.right &&
        view.top <= y + 16 && y <= view.bottom;
}

bool TrainCar::Draw(Rect r) {
    Rect dest;
    if (!IntersectRect(dest, view, r)) {
        return false;
    }

    Rect src;
    src.left = view.left < r.left ? (r.left - view.left) + asset_mask.left : asset_mask.left;
    src.top = view.top < r.top ? (r.top - view.top) : asset_mask.top;
    src.right = r.left + 16 < view.right ? (r.left - view.left) + 16 + asset_mask.left : asset_mask.right;
    src.bottom = r.top + 16 < view.bottom ? (r.top - view.top) + 16 : asset_mask.bottom;

    asset->bitmap->Draw(dest, nullptr, src, flags);

    return true;
}
