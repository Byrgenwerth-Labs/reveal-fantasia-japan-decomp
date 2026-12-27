// actor.c -- external forces applied to an actor

#include "common.h"

/*
================
Actor_add_force

Adds an external displacement to the actor for this frame and marks that a force is active.
Moving things call this so an actor standing on them is carried along during the actor's update.
================
*/
void Actor_add_force(Actor *ap, vec4d *force)
{
    V3D_ADD2(&ap->force, force);
    ap->flags |= 0x200;
}

/*
================
Actor_remove_force

Clears the actor's external force at the end of an update.
Leaves the force in place while flag 0x800 is set so sliding momentum carries into the next frame.
================
*/
void Actor_remove_force(Actor *ap)
{
    if (!(ap->flags & 0x800)) {
        V3D_SET(&ap->force, 0.0f, 0.0f, 0.0f);
        ap->flags &= ~0x200;
    }
}
