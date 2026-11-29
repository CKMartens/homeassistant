"""Animated robot face for the Desk Buddy, drawn with LVGL.

Usage:
  desk_buddy_face:
    id: buddy

  # once LVGL is up (e.g. lvgl: on_boot:)
  - lambda: id(buddy).create(id(face_area));
  # change expression
  - lambda: id(buddy).set_mood("froehlich");
"""

import esphome.codegen as cg
from esphome.components.lvgl.defines import add_lv_use
import esphome.config_validation as cv
from esphome.const import CONF_ID

CODEOWNERS = ["@CKMartens"]
DEPENDENCIES = ["lvgl"]

desk_buddy_face_ns = cg.esphome_ns.namespace("desk_buddy_face")
DeskBuddyFace = desk_buddy_face_ns.class_("DeskBuddyFace", cg.Component)

CONF_IDLE_ANIMATIONS = "idle_animations"

def _enable_lvgl_widgets(config):
    # The face is drawn with lv_arc and lv_line from C++. ESPHome only compiles the
    # LVGL widgets that the YAML uses, so switch these two on explicitly.
    add_lv_use("arc", "line")
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(DeskBuddyFace),
            cv.Optional(CONF_IDLE_ANIMATIONS, default=True): cv.boolean,
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _enable_lvgl_widgets,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_idle_animations(config[CONF_IDLE_ANIMATIONS]))
