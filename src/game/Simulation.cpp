#include "game/Simulation.h"

#include "game/GameState.h"

void stepSimulation(GameState &s, float dt)
{
    const Car before = s.car;

    s.car.update(s.controls, dt);

    if (s.world.collides(s.car))
    {
        // Undo the move that caused the crash and stop the car.
        s.car = before;
        s.car.speed = 0.0f;
        s.gameOver = true;
    }

    s.world.update(dt);
}
