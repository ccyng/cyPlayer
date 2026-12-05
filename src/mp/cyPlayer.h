/*
 *	Copyright 2026-2027 cyPlayer - cy
 */

#pragma once

#include "Game.h"

namespace mp
{
    class cyPlayer : public Base::Game
    {
    public:
        cyPlayer();

        void update(float deltaTime) override;
    };
}
