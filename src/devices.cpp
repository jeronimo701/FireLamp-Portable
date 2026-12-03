/*
Copyright © 2023 Emil Muratov (vortigont)

    This file is part of FireLamp_JeeUI.

    FireLamp_JeeUI is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    FireLamp_JeeUI is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with FireLamp_JeeUI.  If not, see <https://www.gnu.org/licenses/>.

  (Этот файл — часть FireLamp_JeeUI.

   FireLamp_JeeUI - свободная программа: вы можете перераспространять ее и/или
   изменять ее на условиях Стандартной общественной лицензии GNU в том виде,
   в каком она была опубликована Фондом свободного программного обеспечения;
   либо версии 3 лицензии, либо (по вашему выбору) любой более поздней
   версии.

   FireLamp_JeeUI распространяется в надежде, что она будет полезной,
   но БЕЗО ВСЯКИХ ГАРАНТИЙ; даже без неявной гарантии ТОВАРНОГО ВИДА
   или ПРИГОДНОСТИ ДЛЯ ОПРЕДЕЛЕННЫХ ЦЕЛЕЙ. Подробнее см. в Стандартной
   общественной лицензии GNU.

   Вы должны были получить копию Стандартной общественной лицензии GNU
   вместе с этой программой. Если это не так, см.
   <https://www.gnu.org/licenses/>.)
*/

#include "devices.h"
#include "char_const.h"
#include "embuifs.hpp"
#include "interface.h"

// TM1637 disaplay class

// ESPAsyncButton
#include "bencoder.hpp"
// DFPlayer


#include "log.h"


// Device object placesholders

// TM1637 display https://github.com/vortigont/TM1637/


// GPIO button
GPIOButton<ESPEventPolicy> *button = nullptr;
ButtonEventHandler *button_handler = nullptr;
PCNT_Encoder *encoder = nullptr;

// DFPlayer


// ========== Button

// set button lock
void getset_btn_lock(Interface *interf, const JsonObject *data, const char* action){
  if (!button_handler) return;
  if (data && data->size()){
    // set lock state from provided data if there is no interf object
    EVT_POST(LAMP_SET_EVENTS, (*data)[A_dev_btnlock] ? e2int(evt::lamp_t::btnLock) : e2int(evt::lamp_t::btnUnLock));
  } else if (interf && button_handler) {
    // request current state from Button object and send it to the provided Interface
    interf->value(A_dev_btnlock, button_handler->lock());
  }
}

void encoder_cfg_load(JsonVariantConst cfg){
  if (!cfg[T_Active]){
    // encoder disabled or config is invalid
    if (encoder){
      delete encoder;
      encoder = nullptr;
    }
    return;
  }

  if (!encoder){
    encoder = new PCNT_Encoder();
    if (!encoder) return;
  }
  // apply configuration
  encoder->load(cfg);
}

void button_cfg_load(){
  JsonDocument doc;
  if (!embuifs::deserializeFile(doc, T_benc_cfg)) return;      // config is missing, bad

  // setup encoder
  JsonVariantConst _enc( doc[T_encoder] );
  encoder_cfg_load(_enc);

  // setup button
  JsonVariantConst _cfg( doc[T_btn_cfg] );
  button_configure_gpio(_cfg);

  if (!button_handler){
    button_handler = new ButtonEventHandler(doc[T_encoder][T_Active].as<bool>());
    if (!button_handler) return;
    // subscribe only once, when object is newly created
    button_handler->subscribe();
  }

  // load events
  _cfg = doc[T_btn_events];
  button_configure_events(_cfg);
}

void button_configure_gpio(JsonVariantConst cfg){

  if (!cfg[T_enabled]){
     // button disabled or config is invalid
    if (button){
      delete button;
      button = nullptr;
    }
    if (button_handler){
      delete button_handler;
      button_handler = nullptr;
    }
    return;
  }

  int32_t gpio = cfg[T_gpio] | -1;
  if (gpio == -1) return;                 // pin disabled
  bool debn = cfg[T_debounce];

  // create GPIOButton object
  if (!button){
    button = new GPIOButton<ESPEventPolicy> (static_cast<gpio_num_t>(gpio), cfg[T_logicL]);
    if (!button) return;
    button->setDebounce(debn);
    button->timeouts.setLongPress(cfg[T_lpresst]);
    button->timeouts.setMultiClick(cfg[T_mclickt]);
  } else {
    if ( gpio != button->getGPIO() ){
      button->setGPIO(static_cast<gpio_num_t>(gpio), cfg[T_logicL]);
    }
    button->setDebounce(debn);
    button->timeouts.setLongPress(cfg[T_lpresst]);
    button->timeouts.setMultiClick(cfg[T_mclickt]);

    // button obj already exist, so no need to configure it further
    return;
  }

  bool withEncoder = cfg[T_encoder];

  // if encoder is used then I need press/release events
  button->enableEvent(ESPButton::event_t::press, withEncoder);
  button->enableEvent(ESPButton::event_t::release, withEncoder);

  // longPress/autorepeat will only work if encoder is disabled
  button->enableEvent(ESPButton::event_t::longPress, !withEncoder);
  button->enableEvent(ESPButton::event_t::autoRepeat, !withEncoder);
  //button->enableEvent(ESPButton::event_t::longRelease);
  button->enableEvent(ESPButton::event_t::multiClick);

  // set event loop to post events to
  ESPButton::set_event_loop_hndlr(evt::get_hndlr());

  button->enable();
}

void button_configure_events(JsonVariantConst cfg){
  if (button_handler)
    button_handler->load(cfg);     // load config
}

void getset_button_gpio(Interface *interf, const JsonObject *data, const char* action){
  {
    JsonDocument doc;
    if (!embuifs::deserializeFile(doc, T_benc_cfg)) doc.clear();

    // if this is a request with no data, then just provide existing configuration and quit
    if (!data || !(*data).size()){
        if (interf && doc.containsKey(T_btn_cfg)){
            interf->json_frame_value(doc[T_btn_cfg]);
            interf->json_frame_flush();
        }
        return;
    }

    JsonVariant dst = doc[T_btn_cfg].isNull() ? doc[T_btn_cfg].to<JsonObject>() : doc[T_btn_cfg];

    // copy keys to a destination object
    for (JsonPair kvp : *data)
        dst[kvp.key()] = kvp.value();

    embuifs::serialize2file(doc, T_benc_cfg);

    JsonVariantConst cfg(dst);
    // reconfig button
    button_configure_gpio(cfg);
  }

  if (interf) ui_page_setup_devices(interf, nullptr, NULL);
}

void getset_encoder_gpio(Interface *interf, const JsonObject *data, const char* action){
  {
    JsonDocument doc;
    if (!embuifs::deserializeFile(doc, T_benc_cfg)) doc.clear();

    // if this is a request with no data, then just provide existing configuration and quit
    if (!data || !(*data).size()){
      if (interf && doc.containsKey(T_encoder)){
          interf->json_frame_value(doc[T_encoder]);
          interf->json_frame_flush();
      }
      return;
    }

    JsonVariant dst = doc[T_encoder].isNull() ? doc[T_encoder].to<JsonObject>() : doc[T_encoder];

    // copy keys to a destination object
    for (JsonPair kvp : *data)
        dst[kvp.key()] = kvp.value();

    embuifs::serialize2file(doc, T_benc_cfg);

    JsonVariantConst cfg(dst);
    // reconfig encoder
    encoder_cfg_load(cfg);
  }

  if (interf) ui_page_setup_devices(interf, nullptr, NULL);
}

// *** DFPlayer
