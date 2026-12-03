#include "engine/config/ConfigVar.h"
#include "engine/graphics/DebugDraw.h"
#include "engine/entity/EntityPoint.h"
#include "engine/entity/EntityTrigger.h"
#include "engine/script/ScriptManager.h"




EntityPoint::EntityPoint(const Ogre::String& name):
    name_(name),
    position_(Ogre::Vector3::ZERO),
    rotation_(0)
{
}


EntityPoint::~EntityPoint()
{
}


void EntityPoint::UpdateDebug(const Ogre::Vector3* player_position){
    if (EntityTrigger::GetDebugLevel() <= 0) return;
    // A cross: a tall line and two on the floor.
    const float size = 0.3f;
    DEBUG_DRAW.SetColour(Ogre::ColourValue(0.3f, 0.9f, 0.9f, 0.8f));
    DEBUG_DRAW.Line3d(position_ + Ogre::Vector3(0, 0, 0.5f), position_ - Ogre::Vector3(0, 0, 0.5f));
    DEBUG_DRAW.Line3d(position_ + Ogre::Vector3(size, 0, 0), position_ - Ogre::Vector3(size, 0, 0));
    DEBUG_DRAW.Line3d(position_ + Ogre::Vector3(0, size, 0), position_ - Ogre::Vector3(0, size, 0));
    // The name is only written near the player, to keep the text short.
    if (player_position != nullptr && position_.distance(*player_position) > 15.0f) return;
    DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
    DEBUG_DRAW.SetScreenSpace(true);
    DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.CENTER);
    DEBUG_DRAW.SetFadeDistance(30, 40);
    DEBUG_DRAW.Text(position_, 0, 0, name_);
}


const Ogre::String&
EntityPoint::GetName() const
{
    return name_;
}


void
EntityPoint::SetPosition(const Ogre::Vector3& point)
{
    position_ = point;

}


const Ogre::Vector3&
EntityPoint::GetPosition() const
{
    return position_;
}


std::tuple<float, float, float>
EntityPoint::ScriptGetPosition() const
{
    return std::make_tuple(position_.x, position_.y, position_.z);
}


void
EntityPoint::SetRotation(const float rotation)
{
    rotation_ = rotation;
}


float
EntityPoint::GetRotation() const
{
    return rotation_;
}


float
EntityPoint::ScriptGetRotation() const
{
    return rotation_;
}
