/*
 * Copyright (C) 2026 The V-Gears Team
 *
 * This file is part of V-Gears
 *
 * V-Gears is free software: you can redistribute it and/or modify it under
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.0 (GPLv3) of the License.
 *
 * V-Gears is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#include <algorithm>
#include <cstring>
#include <deque>
#include <mutex>
#include "OISAndroid.h"

namespace OIS{

    // The parts of OIS that have a source file of their own.

    const char* Exception::what() const throw(){return eText;}

    void Keyboard::setTextTranslation(TextTranslationMode mode){mTextMode = mode;}

    InputManager::InputManager(const std::string& name):
      m_VersionName("1.3.0"), mInputSystemName(name), m_lircSupport(nullptr), m_wiiMoteSupport(nullptr){}

    InputManager::~InputManager(){
        for (auto& object : mFactoryObjects) object.second->destroyObject(object.first);
        mFactoryObjects.clear();
    }

    unsigned int InputManager::getVersionNumber(){return (1 << 16) | (3 << 8);}
    const std::string& InputManager::getVersionName(){return m_VersionName;}
    const std::string& InputManager::inputSystemName(){return mInputSystemName;}

    int InputManager::getNumberOfDevices(Type type){
        int total = 0;
        for (FactoryCreator* factory : mFactories) total += factory->totalDevices(type);
        return total;
    }

    DeviceList InputManager::listFreeDevices(){
        DeviceList list;
        for (FactoryCreator* factory : mFactories){
            DeviceList free = factory->freeDeviceList();
            list.insert(free.begin(), free.end());
        }
        return list;
    }

    Object* InputManager::createInputObject(Type type, bool buffered, const std::string& vendor){
        Object* object = nullptr;
        for (FactoryCreator* factory : mFactories){
            if (factory->freeDevices(type) > 0 && (vendor.empty() || factory->vendorExist(type, vendor))){
                object = factory->createObject(this, type, buffered, vendor);
                mFactoryObjects[object] = factory;
                break;
            }
        }
        if (object == nullptr) OIS_EXCEPT(E_InputDeviceNonExistant, "No device of that type is available");
        try{object->_initialize();}
        catch (...){
            destroyInputObject(object);
            throw;
        }
        return object;
    }

    void InputManager::destroyInputObject(Object* object){
        if (object == nullptr) return;
        auto found = mFactoryObjects.find(object);
        if (found != mFactoryObjects.end()){
            found->second->destroyObject(object);
            mFactoryObjects.erase(found);
        }
    }

    void InputManager::addFactoryCreator(FactoryCreator* factory){
        if (factory != nullptr) mFactories.push_back(factory);
    }

    void InputManager::removeFactoryCreator(FactoryCreator* factory){
        if (factory == nullptr) return;
        auto found = std::find(mFactories.begin(), mFactories.end(), factory);
        if (found == mFactories.end()) return;
        for (auto it = mFactoryObjects.begin(); it != mFactoryObjects.end();){
            if (it->second == factory){
                factory->destroyObject(it->first);
                it = mFactoryObjects.erase(it);
            }
            else ++ it;
        }
        mFactories.erase(found);
    }

    void InputManager::enableAddOnFactory(AddOnFactories){}
}

namespace VGears{
    namespace AndroidInput{
        namespace{

            /** An event waiting for the engine to capture it. */
            struct Event{
                enum Kind{KEY, MOVE, BUTTON, SCROLL} kind;
                int a;
                int b;
                unsigned int text;
            };

            std::mutex mutex;
            std::deque<Event> events;
            int screen_width = 0;
            int screen_height = 0;

            class Keyboard : public OIS::Keyboard{
                public:
                    Keyboard(OIS::InputManager* creator): OIS::Keyboard("Android", true, 0, creator){
                        std::memset(keys_, 0, sizeof(keys_));
                    }

                    bool isKeyDown(OIS::KeyCode key) const override{return keys_[key & 0xFF] != 0;}

                    const std::string& getAsString(OIS::KeyCode) override{return name_;}

                    void copyKeyStates(char keys[256]) const override{std::memcpy(keys, keys_, sizeof(keys_));}

                    void setBuffered(bool) override{}

                    OIS::Interface* queryInterface(OIS::Interface::IType) override{return nullptr;}

                    void _initialize() override{std::memset(keys_, 0, sizeof(keys_));}

                    void capture() override{
                        std::deque<Event> taken = Take(Event::KEY);
                        for (const Event& event : taken){
                            const OIS::KeyCode key = static_cast<OIS::KeyCode>(event.a);
                            const bool pressed = event.b != 0;
                            keys_[key & 0xFF] = pressed ? 1 : 0;
                            if (mListener == nullptr) continue;
                            const OIS::KeyEvent arg(this, key, event.text);
                            if (pressed) mListener->keyPressed(arg);
                            else mListener->keyReleased(arg);
                        }
                    }

                    /**
                     * Takes the pending events that are of the kinds of this device, in order. Events of the keyboard
                     * and of the mouse are in one queue, so the order between them is kept.
                     */
                    static std::deque<Event> Take(Event::Kind kind){
                        std::lock_guard<std::mutex> lock(mutex);
                        std::deque<Event> taken;
                        for (auto it = events.begin(); it != events.end();){
                            const bool keyboard = it->kind == Event::KEY;
                            if (keyboard == (kind == Event::KEY)){
                                taken.push_back(*it);
                                it = events.erase(it);
                            }
                            else ++ it;
                        }
                        return taken;
                    }

                private:
                    char keys_[256];
                    std::string name_ = "";
            };

            class Mouse : public OIS::Mouse{
                public:
                    Mouse(OIS::InputManager* creator): OIS::Mouse("Android", true, 0, creator){}

                    void setBuffered(bool) override{}

                    OIS::Interface* queryInterface(OIS::Interface::IType) override{return nullptr;}

                    void _initialize() override{
                        mState.clear();
                        mState.width = screen_width;
                        mState.height = screen_height;
                    }

                    void capture() override{
                        std::deque<Event> taken = Keyboard::Take(Event::MOVE);
                        mState.width = screen_width > 0 ? screen_width : mState.width;
                        mState.height = screen_height > 0 ? screen_height : mState.height;
                        for (const Event& event : taken){
                            mState.X.rel = mState.Y.rel = mState.Z.rel = 0;
                            switch (event.kind){
                                case Event::MOVE:
                                    mState.X.rel = event.a - mState.X.abs;
                                    mState.Y.rel = event.b - mState.Y.abs;
                                    mState.X.abs = event.a;
                                    mState.Y.abs = event.b;
                                    if (mListener != nullptr) mListener->mouseMoved(OIS::MouseEvent(this, mState));
                                    break;
                                case Event::SCROLL:
                                    mState.Z.rel = event.a;
                                    mState.Z.abs += event.a;
                                    if (mListener != nullptr) mListener->mouseMoved(OIS::MouseEvent(this, mState));
                                    break;
                                case Event::BUTTON:
                                    if (event.b != 0) mState.buttons |= 1 << event.a;
                                    else mState.buttons &= ~(1 << event.a);
                                    if (mListener != nullptr){
                                        const OIS::MouseEvent arg(this, mState);
                                        const OIS::MouseButtonID id = static_cast<OIS::MouseButtonID>(event.a);
                                        if (event.b != 0) mListener->mousePressed(arg, id);
                                        else mListener->mouseReleased(arg, id);
                                    }
                                    break;
                                default:
                                    break;
                            }
                        }
                    }

            };

            class Factory : public OIS::FactoryCreator{
                public:
                    OIS::DeviceList freeDeviceList() override{
                        OIS::DeviceList list;
                        if (!keyboard_) list.insert(std::make_pair(OIS::OISKeyboard, std::string("Android")));
                        if (!mouse_) list.insert(std::make_pair(OIS::OISMouse, std::string("Android")));
                        return list;
                    }

                    int totalDevices(OIS::Type type) override{
                        return type == OIS::OISKeyboard || type == OIS::OISMouse ? 1 : 0;
                    }

                    int freeDevices(OIS::Type type) override{
                        if (type == OIS::OISKeyboard) return keyboard_ ? 0 : 1;
                        if (type == OIS::OISMouse) return mouse_ ? 0 : 1;
                        return 0;
                    }

                    bool vendorExist(OIS::Type type, const std::string& vendor) override{
                        return totalDevices(type) > 0 && (vendor.empty() || vendor == "Android");
                    }

                    OIS::Object* createObject(
                      OIS::InputManager* creator, OIS::Type type, bool, const std::string& = ""
                    ) override{
                        if (type == OIS::OISKeyboard && !keyboard_) return keyboard_ = new Keyboard(creator);
                        if (type == OIS::OISMouse && !mouse_) return mouse_ = new Mouse(creator);
                        OIS_EXCEPT(OIS::E_InputDeviceNotSupported, "Android has no such device");
                    }

                    void destroyObject(OIS::Object* object) override{
                        if (object == keyboard_) keyboard_ = nullptr;
                        if (object == mouse_) mouse_ = nullptr;
                        delete object;
                    }

                private:
                    Keyboard* keyboard_ = nullptr;
                    Mouse* mouse_ = nullptr;
            };

            class Manager : public OIS::InputManager{
                public:
                    Manager(): OIS::InputManager("Android"){}

                    ~Manager() override{
                        // The devices are destroyed by the base class, which needs the factory to be there.
                        for (auto& object : mFactoryObjects) object.second->destroyObject(object.first);
                        mFactoryObjects.clear();
                    }

                    void _initialize(OIS::ParamList&) override{addFactoryCreator(&factory_);}

                private:
                    Factory factory_;
            };
        }

        void InjectKey(OIS::KeyCode key, bool pressed, unsigned int text){
            std::lock_guard<std::mutex> lock(mutex);
            events.push_back({Event::KEY, static_cast<int>(key), pressed ? 1 : 0, text});
        }

        void InjectPointerMove(int x, int y){
            std::lock_guard<std::mutex> lock(mutex);
            events.push_back({Event::MOVE, x, y, 0});
        }

        void InjectPointerButton(OIS::MouseButtonID button, bool pressed){
            std::lock_guard<std::mutex> lock(mutex);
            events.push_back({Event::BUTTON, static_cast<int>(button), pressed ? 1 : 0, 0});
        }

        void InjectScroll(int amount){
            std::lock_guard<std::mutex> lock(mutex);
            events.push_back({Event::SCROLL, amount, 0, 0});
        }

        void SetScreenSize(int width, int height){
            std::lock_guard<std::mutex> lock(mutex);
            screen_width = width;
            screen_height = height;
        }

        OIS::InputManager* CreateManager(OIS::ParamList& parameters){
            Manager* manager = new Manager();
            manager->_initialize(parameters);
            return manager;
        }
    }
}

namespace OIS{
    InputManager* InputManager::createInputSystem(std::size_t){
        ParamList parameters;
        return createInputSystem(parameters);
    }

    InputManager* InputManager::createInputSystem(ParamList& parameters){
        return VGears::AndroidInput::CreateManager(parameters);
    }

    void InputManager::destroyInputSystem(InputManager* manager){delete manager;}
}
