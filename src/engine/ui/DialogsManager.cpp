/*
 * Copyright (C) 2022 The V-Gears Team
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

#include "engine/ui/DialogsManager.h"
#include "engine/config/ConfigVar.h"
#include "engine/graphics/DebugDraw.h"
#include "common/Logger.h"
#include "TextHandler.h"

/**
 * Dialog manager singleton.
 */
template<>DialogsManager *Ogre::Singleton< DialogsManager >::msSingleton = NULL;

ConfigVar cv_debug_message("debug_message", "Draw message debug", "0");

Ogre::String message_state_string[5] = {
  "Closed", "Show Window", "Show Text", "Opened", "Hide Window"
};



DialogsManager::DialogsManager():
  next_pressed_(false),
  next_repeated_(false),
  up_pressed_(false),
  down_pressed_(false),
  limit_area_(NULL),
  map_name_(""),
  timer_window_id_(-1),
  timer_seconds_(0),
  message_speed_(127)
{LOG_TRIVIAL("DialogsManager created.");}

DialogsManager::~DialogsManager(){
    for (unsigned int i = 0; i < messages_.size(); ++i) delete messages_[i];
    LOG_TRIVIAL("DialogsManager destroyed.");
}

void DialogsManager::Initialise(){
    UiWidget* g_widget = UiManager::getSingletonPtr()->GetWidget("Dialog");
    if (g_widget == NULL){
        LOG_ERROR("Can't create DialogsManager because Widget 'Dialog' not founded.");
        return;
    }
    limit_area_ = g_widget->GetChild("LimitArea");
    if (limit_area_ == NULL){
        LOG_ERROR(
          "Can't create DialogsManager because Widget 'LimitArea' not founded in Widget 'Dialog'."
        );
        return;
    }
    unsigned int num = limit_area_->GetNumberOfChildren();
    for (unsigned int i = 0; i < num; ++i){
        UiWidget* widget = limit_area_->GetChild(i);
        UiTextArea* text_area = static_cast<UiTextArea*>(widget->GetChild("TextArea"));
        if (text_area == NULL){
            LOG_ERROR(
              "Can't create dialog '" +widget->GetName()
              + "' because because text_area with name 'TextArea' is missing."
            );
            continue;
        }
        MessageData* data = new MessageData();
        data->widget = widget;
        data->window = widget->GetChild("Window");
        data->text_area = text_area;
        //data->text_area->SetTextPrintSpeed(256);
        data->text_area->SetTextPrintSpeed(message_speed_);
        //data->text_area->SetTextScrollTime(0.267f);
        data->text_area->SetTextScrollTime(0.1f);
        data->cursor = widget->GetChild("Cursor");
        if (data->cursor != NULL) data->cursor->GetY(data->cursor_percent_y, data->cursor_y);
        messages_.push_back(data);
    }
    LOG_TRIVIAL("DialogsManager initialized.");
}

void DialogsManager::SetMessageSpeed(const float speed){
    message_speed_ = speed;
    for (MessageData* data : messages_) data->text_area->SetTextPrintSpeed(message_speed_);
}

void DialogsManager::Input(const VGears::Event& input){
    if (input.type == VGears::ET_KEY_PRESS && input.event == "CONFIRM") next_pressed_ = true;
    else if (input.type == VGears::ET_KEY_REPEAT && input.event == "CONFIRM")
        next_repeated_ = true;
    else if (input.type == VGears::ET_KEY_PRESS && input.event == "message_up") up_pressed_ = true;
    else if (input.type == VGears::ET_KEY_PRESS && input.event == "message_down")
        down_pressed_ = true;
}

void DialogsManager::UpdateDebug(){}

void DialogsManager::OnResize(){}

void DialogsManager::ClearField(){
    for (unsigned int i = 0; i < messages_.size(); ++ i){
        HideMessage(i);
        ResetMessageMode(i);
    }
}

void DialogsManager::ClearBattle(){
    for (unsigned int i = 0; i < battle_messages_.size(); ++ i) HideMessage(i);
}

void DialogsManager::ClearWorld(){
    for (unsigned int i = 0; i < messages_.size(); ++ i){
        HideMessage(i);
        ResetMessageMode(i);
    }
}

void DialogsManager::ScriptSetMapName(const char* text_id){
    std::string text = TextHandler::getSingleton().GetDialogText(text_id);
    SetMapName(text);
}

void DialogsManager::SetMapName(std::string name){map_name_ = name;}

std::string DialogsManager::GetMapName(){return map_name_;}

void DialogsManager::OpenDialog(const char* d_name, int x, int y, int w, int h){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("dialog_open: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    MessageData* data = messages_[id];
    if (data->state != MS_CLOSED){
        LOG_TRIVIAL(
          "dialog_open: dialog '" + Ogre::String(d_name) + "' already created. Close it first."
        );
        return;
    }
    // The mode is for the script that set it. When another one opens the window it is the default.
    if (!data->mode_owner.empty()){
        const ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
        if (data->mode_owner != script.entity + "/" + script.function) ResetMessageMode(id);
    }
    // The cursor of a choice (set_cursor) belongs to one text: one left over from a window that was
    // closed without choosing (a map change in the middle of an ASK) must not show in this one.
    data->show_cursor = false;
    data->x = x;
    data->y = y;
    data->w = w;
    data->h = h;
    LOG_TRIVIAL(
      "dialog_open: dialog(" + std::to_string(x) + "," + std::to_string(y) + ","
      + std::to_string(w) + "," + std::to_string(h) + ")"
    );
}

void DialogsManager::ScriptMove(const char* d_name, const int x, const int y){
    const int id = GetMessageId(d_name);
    if (id == -1) return;
    MessageData* data = messages_[id];
    data->x += x;
    data->y += y;
    if (data->state != MS_CLOSED){
        data->widget->SetX(0, data->x);
        data->widget->SetY(0, data->y);
    }
}

void DialogsManager::ScriptReset(const char* d_name){
    const int id = GetMessageId(d_name);
    if (id == -1) return;
    // The values of ff7.exe (0x630954): the second window is at the bottom.
    messages_[id]->x = 8;
    messages_[id]->y = (Ogre::String(d_name) == "1") ? 149 : 8;
    messages_[id]->w = 304;
    messages_[id]->h = 74;
    ResetMessageMode(id);
}

void DialogsManager::SetText(const char* d_name, const char* text){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("[SCRIPT] show_text: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    MessageData* data = messages_[id];
    // XML data can change dialog w/h VS what is in the lua script
    float width = 0.0f;
    float height = 0.0f;
    TiXmlNode* xmlText = TextHandler::getSingleton().GetDialog(text, width, height);
    // A text with nothing in it (the dialogs that were removed from the game but are still in the
    // scripts, as the ones of Aerith in the entrance of the Honey Bee Inn) is not shown, and the
    // scripts go on as if it had been closed. The windows of the timers and the numbers do show
    // what they have, not the text.
    if (
      xmlText != NULL && xmlText->NoChildren() && data->number_digits <= 0
      && static_cast<int>(id) != timer_window_id_
    ){
        data->last_text = text;
        return;
    }
    if (xmlText != NULL){
        ShowMessage(
          id, data->x, data->y,
          width == 0.0f ? data->w : width,
          height == 0.0f ? data->h : height
        );
        messages_[id]->text_area->SetText(xmlText);
        data->last_text = text;
        if (data->number_digits > 0)
            messages_[id]->text_area->PutNumber(data->number, data->number_digits);
    }
    else{
        ShowMessage(id, data->x, data->y, data->w, data->h);
        messages_[id]->text_area->SetText(std::string("[ERROR string not found:] ") + text);
    }
    // The text of a timer window is the time, not the text of the message.
    if (static_cast<int>(id) == timer_window_id_) RenderTimer();
}

std::string DialogsManager::ScriptShowTextAt(
  const char* text, const int x, const int y, const int width, const int height
){
    if (text == nullptr || limit_area_ == nullptr) return "";
    for (size_t i = 0; i < messages_.size(); ++ i){
        if (messages_[i]->widget->GetName() == "Timer") continue;
        if (messages_[i]->state != MS_CLOSED) continue;
        MessageData* data = messages_[i];
        data->clickable = false;
        data->closeable = false;
        data->shown_at = true;
        data->show_cursor = false;
        data->show_window = true;
        data->auto_close = false;
        ShowMessage(static_cast<int>(i), x, y, width, height);
        data->text_area->SetText(std::string(text));
        return data->widget->GetName();
    }
    return "";
}

bool DialogsManager::ShowScriptMessage(const char* text){
    if (text == nullptr || limit_area_ == nullptr) return false;

    int message_id = -1;
    for (size_t i = 0; i < messages_.size(); ++i){
        if (messages_[i]->widget->GetName() == "Timer") continue;
        if (messages_[i]->state == MS_CLOSED){
            message_id = static_cast<int>(i);
            break;
        }
    }
    if (message_id < 0) return false;

    MessageData* data = messages_[message_id];
    data->clickable = true;
    data->closeable = true;
    data->show_cursor = false;
    data->show_window = true;
    data->auto_close = false;
    ShowMessage(message_id, 16, 176, 288, 56);
    data->text_area->SetText(text);
    return true;
}

void DialogsManager::SetNumber(const char* d_name, const int value, const int digits){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("SetNumber: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    MessageData* data = messages_[id];
    data->number = std::to_string(value);
    data->number_digits = digits;
    // The window is already showing its text: write the new number in it. If the number is already
    // in the text it is changed in place. Writing the text again would print it from the start
    // every time, and a number that changes at every frame (the dial of a safe) would never be seen.
    if (data->state != MS_CLOSED && data->text_area->ReplaceNumber(data->number, data->number_digits)){
    }
    else if (data->state != MS_CLOSED && !data->last_text.empty()){
        float width = 0.0f;
        float height = 0.0f;
        TiXmlNode* xml_text = TextHandler::getSingleton().GetDialog(
          data->last_text.c_str(), width, height
        );
        if (xml_text != NULL){
            data->text_area->SetText(xml_text);
            data->text_area->PutNumber(data->number, data->number_digits);
        }
    }
}

void DialogsManager::SetNumeric(const char* d_name, const bool numeric, const bool timer){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("SetNumeric: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    if (numeric){
        messages_[id]->text_area->SetFont("FFVIITimerFont");
        // The digits are taller than the area left by the usual padding of a small window, and the
        // text would overflow and not be shown.
        messages_[id]->text_area->SetPadding(0, 0, 0, 0);
        if (timer){
            messages_[id]->numeric = false;
            messages_[id]->timer = true;
            timer_window_id_ = id;
        }
        else{
            // A number window shows its text as any other, with the number in it (WNUMB).
            messages_[id]->text_area->SetFont("FFVIIFont");
            messages_[id]->text_area->SetPadding(3, 5, 3, 5);
            messages_[id]->numeric = true;
            messages_[id]->timer = false;
        }
    }
    else{
        messages_[id]->text_area->SetFont("FFVIIFont");
        messages_[id]->text_area->SetPadding(3, 5, 3, 5);
        messages_[id]->numeric = false;
        messages_[id]->timer = false;
        timer_window_id_ = -1;
    }
}

void DialogsManager::UpdateTimer(const unsigned int seconds){
    timer_seconds_ = seconds;
    RenderTimer();
}

bool DialogsManager::IsTimerWindow(const char* d_name) const{
    const int id = GetMessageId(d_name);
    return id != -1 && id == timer_window_id_;
}

void DialogsManager::RenderTimer(){
    if (timer_window_id_ == -1 || timer_window_id_ >= static_cast<int>(messages_.size())) return;
    std::string m = std::to_string(timer_seconds_ / 60);
    while (m.size() < 2) m = "0" + m;
    std::string s = std::to_string(timer_seconds_ % 60);
    while (s.size() < 2) s = "0" + s;
    messages_[timer_window_id_]->text_area->SetText(m + ":" + s);
}

void DialogsManager::SetMode(const char* d_name, const int bg, const bool closeable){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("SetMode: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    messages_[id]->closeable = closeable;
    {
        const ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
        messages_[id]->mode_owner = script.entity + "/" + script.function;
    }
    switch (bg){
        case 1:
            messages_[id]->visible = false;
            messages_[id]->translucent = false;
            for (int i = 0; i < messages_[id]->window->GetNumberOfChildren(); i ++)
                messages_[id]->window->GetChild(i)->SetAlpha(0.0);
            break;
        case 2:
            messages_[id]->visible = true;
            messages_[id]->translucent = true;
            if (messages_[id]->window->GetChild("Center") != nullptr)
                messages_[id]->window->GetChild("Center")->SetAlpha(0.35);
            break;
        default:
            messages_[id]->visible = true;
            messages_[id]->translucent = false;
            for (int i = 0; i < messages_[id]->window->GetNumberOfChildren(); i ++)
                messages_[id]->window->GetChild(i)->SetAlpha(1.0);
            break;
    }
}

int DialogsManager::Sync(const char* d_name){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("sync: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return 1;
    }
    // A window that is not shown has nothing to wait for (the text was empty, or nothing was set):
    // the script would wait for a close that never comes, with the player locked.
    if (messages_[id]->state == MS_CLOSED) return 1;
    ScriptId script = ScriptManager::getSingleton().GetCurrentScriptId();
    messages_[id]->sync.push_back(script);
    return -1;
}

void DialogsManager::Hide(const char* d_name){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("hide: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    if (messages_[id]->state == MS_CLOSED){
        LOG_TRIVIAL("hide: dialog '" + Ogre::String(d_name) + "' already closed. Open it first.");
        return;
    }
    messages_[id]->auto_close = true;
}

void DialogsManager::SetVariable(const char* d_name, const char* name, const char* value){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("set_variable: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    messages_[id]->text_area->SetVariable(name, value);
}

void DialogsManager::SetClickable(const char* d_name, const bool clickable){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("set_clickable: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    messages_[id]->clickable = clickable;
}

void DialogsManager::SetCursor(const char* d_name, const int first_row, const int last_row){
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("set_cursor: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return;
    }
    if (messages_[id]->state != MS_CLOSED){
        LOG_TRIVIAL(
          "set_cursor: dialog '" + Ogre::String(d_name) + "' already shown. Close it first."
        );
        return;
    }
    messages_[id]->show_cursor = true;
    // Nothing is chosen until the player does: a window that the script closes leaves no choice.
    messages_[id]->cursor_row_selected = -1;
    messages_[id]->cursor_row_current = first_row;
    messages_[id]->cursor_row_first = first_row;
    messages_[id]->cursor_row_last = last_row;
}

int DialogsManager::GetCursor(const char* d_name) const{
    int id = GetMessageId(d_name);
    if (id == -1){
        LOG_TRIVIAL("get_cursor: dialog '" + Ogre::String(d_name) + "' doesn't exist.");
        return 0;
    }
    return messages_[id]->cursor_row_selected;
}

bool DialogsManager::HasOpenChoice() const{
    for (const MessageData* message : messages_){
        if (message != nullptr && message->show_cursor && message->state != MS_CLOSED) return true;
    }
    return false;
}

bool DialogsManager::IsClosed(const char* d_name) const{
    const int id = GetMessageId(d_name);
    return id == -1 || messages_[id]->state == MS_CLOSED;
}

void DialogsManager::ShowMessage(
  const int id, const int x, const int y, const int width, const int height
){
    // Add 5 pixels, to compensate character width operation roundowns.
    int extra_width = width + 5;
    // Handle error when dialog window cross border of limit area. The vertical check uses the
    // height of the area (it used its width, so windows that went past the bottom were not moved
    // back unless they were beyond 320).
    float la_percent_width, la_width;
    limit_area_->GetWidth(la_percent_width, la_width);
    float move_back_x = 0;
    if (x + extra_width > la_width) move_back_x = x + extra_width - la_width;
    float la_percent_height, la_height;
    limit_area_->GetHeight(la_percent_height, la_height);
    float move_back_y = 0;
    if (y + height > la_height) move_back_y = y + height - la_height;
    LOG_TRIVIAL(
      "dialog window " + std::to_string(id) + ": requested (" + std::to_string(x) + ","
      + std::to_string(y) + "," + std::to_string(width) + "," + std::to_string(height)
      + "), shown at (" + std::to_string(x - move_back_x) + "," + std::to_string(y - move_back_y)
      + ") in a limit area of " + std::to_string(la_width) + "x" + std::to_string(la_height)
    );
    messages_[id]->widget->SetX(0, x - move_back_x);
    messages_[id]->widget->SetY(0, y - move_back_y);
    messages_[id]->widget->SetWidth(0, extra_width);
    messages_[id]->widget->SetHeight(0, height);
    messages_[id]->widget->SetVisible(true);
    messages_[id]->auto_close = false;
    if (messages_[id]->window != NULL && messages_[id]->show_window == true){
        messages_[id]->window->SetVisible(true);
        messages_[id]->window->PlayAnimation("Show", UiAnimation::ONCE, 0, -1);
    }
    // The geometry is not updated while a widget is hidden: without this the window would be drawn
    // once with the size and position it had when it was hidden (or the whole limit area, the first
    // time) before the next update, a flash across the screen.
    messages_[id]->widget->UpdateTransformationTree();
    messages_[id]->state = MS_SHOW_WINDOW;
}

void DialogsManager::HideMessage(const int id){
    messages_[id]->auto_close = false;
    messages_[id]->state = MS_CLOSED;
    // A window of show_text_at doesn't leave its mode to the next text that uses it.
    if (messages_[id]->shown_at){
        messages_[id]->shown_at = false;
        messages_[id]->clickable = true;
        messages_[id]->closeable = true;
    }
    // The number of a number window (WNUMB) belongs to it while it is open: the next text of the
    // window has no number, or its spaces (the new lines of the texts) would be filled with it.
    messages_[id]->number.clear();
    messages_[id]->number_digits = 0;
    messages_[id]->last_text.clear();
    messages_[id]->show_cursor = false;
    if (messages_[id]->window != NULL) messages_[id]->window->SetVisible(false);
    if (messages_[id]->cursor != NULL) messages_[id]->cursor->SetVisible(false);
    messages_[id]->text_area->SetVisible(false);
    messages_[id]->widget->SetVisible(false);
    for (unsigned int i = 0; i < messages_[id]->sync.size(); ++ i)
        ScriptManager::getSingleton().ContinueScriptExecution(messages_[id]->sync[i]);
    messages_[id]->sync.clear();
    // The mode (WMODE) is not reset here: it is kept for the script that set it, so one that is
    // set once is used by all the messages that script opens, as in the scenes that show several
    // texts over a black screen, with no window. See OpenDialog. It is also reset when the
    // field changes.
}

void DialogsManager::ResetMessageMode(const int id){
    messages_[id]->mode_owner.clear();
    messages_[id]->closeable = true;
    messages_[id]->visible = true;
    messages_[id]->translucent = false;
    // A window of a previous map that showed the countdown or a number is an ordinary one again. If
    // not, the countdown would be drawn over the dialogs of the next maps that use the same window.
    if (messages_[id]->timer || messages_[id]->numeric){
        messages_[id]->text_area->SetFont("FFVIIFont");
        messages_[id]->text_area->SetPadding(3, 5, 3, 5);
        messages_[id]->timer = false;
        messages_[id]->numeric = false;
    }
    if (timer_window_id_ == id) timer_window_id_ = -1;
    if (messages_[id]->window != NULL){
        for (int i = 0; i < messages_[id]->window->GetNumberOfChildren(); i ++)
            messages_[id]->window->GetChild(i)->SetAlpha(1.0);
    }
}

int DialogsManager::GetMessageId(const char* d_name) const{
    for (unsigned int i = 0; i < messages_.size(); ++ i)
        if (messages_[i]->widget->GetName() == Ogre::String(d_name)) return i;
    return -1;
}

bool DialogsManager::AutoCloseCheck(const unsigned int id){
    if (messages_[id]->auto_close == true){
        messages_[id]->text_area->PlayAnimation("Hide", UiAnimation::ONCE, 0, -1);
        if (messages_[id]->window != NULL)
            messages_[id]->window->PlayAnimation("Hide", UiAnimation::ONCE, 0, -1);
        messages_[id]->state = MS_HIDE_WINDOW;
        return true;
    }
    return false;
}

void DialogsManager::UpdateField(){
    for (unsigned int i = 0; i < messages_.size(); ++ i){
        switch(messages_[i]->state){
            case MS_SHOW_WINDOW:
                {
                    if (
                      (messages_[i]->window == NULL)
                      || (messages_[i]->window->GetCurrentAnimationName() == Ogre::BLANKSTRING)
                    ){
                        messages_[i]->text_area->PlayAnimation("Show", UiAnimation::ONCE, 0, -1);
                        messages_[i]->text_area->SetVisible(true);
                        messages_[i]->state = MS_SHOW_TEXT;
                    }
                }
                break;
            case MS_SHOW_TEXT:
                {
                    if (AutoCloseCheck(i) == true) break;
                    if (messages_[i]->clickable == true){
                        if (next_pressed_ == true) messages_[i]->text_area->InputPressed();
                        if (next_repeated_ == true) messages_[i]->text_area->InputRepeated();
                    }

                    if (messages_[i]->text_area->GetTextState() == TS_DONE){
                        messages_[i]->state = MS_OPENED;
                        if (messages_[i]->cursor != NULL && messages_[i]->show_cursor == true){
                            messages_[i]->cursor->SetY(
                              messages_[i]->cursor_percent_y,
                              messages_[i]->cursor_y + messages_[i]->cursor_row_current
                                * messages_[i]->text_area->GetFont()->GetHeight()
                            );
                            messages_[i]->cursor->SetVisible(true);
                        }
                    }
                }
                break;
            case MS_OPENED:
                {
                    if (messages_[i]->clickable == true && next_pressed_ == true){
                        if (messages_[i]->closeable == true){
                            messages_[i]->auto_close = true;
                            if ((messages_[i]->cursor != NULL) && (messages_[i]->show_cursor == true)){
                                messages_[i]->show_cursor = false;
                                messages_[i]->cursor_row_selected = messages_[i]->cursor_row_current;
                                messages_[i]->cursor->SetVisible(false);
                            }
                        }
                    }
                    if (AutoCloseCheck(i) == true) break;
                    if (
                      (messages_[i]->cursor != NULL)
                      && (messages_[i]->show_cursor == true)
                      && (messages_[i]->clickable == true)
                    ){
                        if (up_pressed_ == true) messages_[i]->cursor_row_current -= 1;
                        else if (down_pressed_ == true) messages_[i]->cursor_row_current += 1;
                        messages_[i]->cursor_row_current =
                          (messages_[i]->cursor_row_current < messages_[i]->cursor_row_first)
                            ? messages_[i]->cursor_row_last : messages_[i]->cursor_row_current;
                        messages_[i]->cursor_row_current =
                          (messages_[i]->cursor_row_current > messages_[i]->cursor_row_last)
                            ? messages_[i]->cursor_row_first : messages_[i]->cursor_row_current;
                        messages_[i]->cursor->SetY(
                          messages_[i]->cursor_percent_y,
                          messages_[i]->cursor_y + messages_[i]->cursor_row_current
                            * messages_[i]->text_area->GetFont()->GetHeight()
                        );
                    }
                }
                break;
            case MS_HIDE_WINDOW:
                {
                    if (
                      (messages_[i]->window == NULL)
                      || (messages_[i]->window->GetCurrentAnimationName() == Ogre::BLANKSTRING)
                    ) HideMessage(i);
                }
            break;
        }
    }

    if (cv_debug_message.GetB() == true){
        DEBUG_DRAW.SetColour(Ogre::ColourValue::White);
        DEBUG_DRAW.SetTextAlignment(DEBUG_DRAW.LEFT);
        DEBUG_DRAW.SetScreenSpace(true);
        // The list is in the bottom left corner.
        float y = DEBUG_DRAW.ScreenHeight() - 10.0f - 16.0f * messages_.size();
        for (unsigned int i = 0; i < messages_.size(); ++ i){
            Ogre::String caption;
            caption += "Message " + Ogre::StringConverter::toString(i) + ": "
              + message_state_string[messages_[i]->state];

            if (messages_[i]->state == MS_SHOW_TEXT){
                caption += " ("
                  + Ogre::StringConverter::toString(int(messages_[i]->text_area->GetTextLimit()))
                  + "/" + Ogre::StringConverter::toString(messages_[i]->text_area->GetTextSize());

                switch(messages_[i]->text_area->GetTextState()){
                    case TS_PAUSE_OK: caption += " pause ok"; break;
                    case TS_PAUSE_TIME:
                        caption += " pause time " + Ogre::StringConverter::toString(
                          int(messages_[i]->text_area->GetPauseTime())
                        );
                        break;
                    case TS_OVERFLOW: caption += " overflow"; break;
                    case TS_NEXT_PAGE: caption += " next page"; break;
                    case TS_SCROLL_TEXT: caption += " scroll"; break;
                }
                caption += ")";
            }
            DEBUG_DRAW.Text(10, y, caption);
            y += 16;
        }
    }
    next_pressed_ = false;
    next_repeated_ = false;
    up_pressed_ = false;
    down_pressed_ = false;
}

void DialogsManager::UpdateBattle(){}

void DialogsManager::UpdateWorld(){UpdateField();}
