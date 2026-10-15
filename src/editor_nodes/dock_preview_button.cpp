#include "dock_preview_button.h"
#include "../misc/setting_contants.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/editor_resource_preview.hpp>
#include <godot_cpp/classes/tween.hpp>
#include <godot_cpp/classes/property_tweener.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/theme.hpp>
#include <godot_cpp/classes/style_box.hpp>

using namespace godot;

void DockPreviewButton::_bind_methods() {
    ClassDB::bind_method(D_METHOD("onItemSelect"), &DockPreviewButton::onItemSelect);
    ClassDB::bind_method(D_METHOD("onPreviewThumbnailReady", "path", "preview", "thumbnailPreview", "resourceName"), &DockPreviewButton::onPreviewThumbnailReady);
}

void DockPreviewButton::_notification(int what) {
    if (what == NOTIFICATION_DRAW) {
        if (_iconType == IconType::Square) {
            drawBackground(get_draw_mode());
        } else {
            setTextureColor(get_draw_mode());
        }
    }
}

DockPreviewButton::DockPreviewButton() {
    _iconType = IconType::Square;
    _margin = 0;
}

DockPreviewButton::~DockPreviewButton() {}

void DockPreviewButton::_ready() {
    set_custom_minimum_size(Vector2(48, 48));
    set_ignore_texture_size(true);
    set_stretch_mode(TextureButton::StretchMode::STRETCH_SCALE);
    set_toggle_mode(true);
    set_anchors_and_offsets_preset(Control::LayoutPreset::PRESET_FULL_RECT);
    set_anchor(Side::SIDE_RIGHT, 1.0);
    set_anchor(Side::SIDE_BOTTOM, 1.0);
    set_h_grow_direction(GrowDirection::GROW_DIRECTION_BOTH);
    set_v_grow_direction(GrowDirection::GROW_DIRECTION_BOTH);

    _marginContainer = memnew(MarginContainer);
    _marginContainer->set_anchors_and_offsets_preset(Control::LayoutPreset::PRESET_FULL_RECT);
    _marginContainer->set_anchor(Side::SIDE_RIGHT, 1.0);
    _marginContainer->set_anchor(Side::SIDE_BOTTOM, 1.0);
    _marginContainer->set_h_grow_direction(GrowDirection::GROW_DIRECTION_BOTH);
    _marginContainer->set_v_grow_direction(GrowDirection::GROW_DIRECTION_BOTH);
    add_child(_marginContainer);

    _textureRect = memnew(TextureRect);
    _textureRect->set_expand_mode(TextureRect::ExpandMode::EXPAND_IGNORE_SIZE);
    _marginContainer->add_child(_textureRect);

    _label = memnew(Label);
    _label->set_horizontal_alignment(HorizontalAlignment::HORIZONTAL_ALIGNMENT_CENTER);
    _label->set_vertical_alignment(VerticalAlignment::VERTICAL_ALIGNMENT_CENTER);
    _label->set((StringName)"theme_override_font_sizes/font_size", 10);
    _marginContainer->add_child(_label);

    _textureSquare = ResourceLoader::get_singleton()->load("res://addons/terrabrush/Assets/Buttons/square_white.png");
    _textureCircle = ResourceLoader::get_singleton()->load("res://addons/terrabrush/Assets/Buttons/circle_white.png");
    _textureCircleWithSign = ResourceLoader::get_singleton()->load("res://addons/terrabrush/Assets/Buttons/circle_sign_white.png");

    connect("pressed", Callable(this, "onItemSelect"));

    if (!_buttonImage.is_null()) {
        setTextureImage(_buttonImage);
    }

    calculateTextures();

    _textureRect->set_modulate(_iconTint);

    if (_marginContainer != nullptr) {
        if (_margin > 0) {
            _marginContainer->set((StringName)"theme_override_constants/margin_left", _margin);
            _marginContainer->set((StringName)"theme_override_constants/margin_right", _margin);
            _marginContainer->set((StringName)"theme_override_constants/margin_top", _margin);
            _marginContainer->set((StringName)"theme_override_constants/margin_bottom", _margin);
        } else {
            _marginContainer->set("theme_override_constants/margin_left", 0);
            _marginContainer->set("theme_override_constants/margin_top", 0);
            _marginContainer->set("theme_override_constants/margin_right", 0);
            _marginContainer->set("theme_override_constants/margin_bottom", 0);
        }
    }

    if (_label != nullptr && !_text.is_empty()) {
        _label->set_text(_text);
    }
}

Ref<Texture2D> DockPreviewButton::get_buttonImage() const {
    return _buttonImage;
}
void DockPreviewButton::set_buttonImage(const Ref<Texture2D> &value) {
    _buttonImage = value;
}

void DockPreviewButton::set_iconType(const IconType value) {
    _iconType = value;
}

void DockPreviewButton::set_margin(const int value) {
    _margin = value;
}

void DockPreviewButton::set_text(const String value) {
    _text = value;
}

void DockPreviewButton::set_onSelect(const Callable value) {
    _onSelect = value;
}

void DockPreviewButton::set_blackBackground(const bool value) {
    _blackBackground = value;
}

void DockPreviewButton::set_dimWhenInactive(const bool value) {
    _dimWhenInactive = value;
}

void DockPreviewButton::set_iconTint(const Color value) {
    _iconTint = value;

    if (_textureRect != nullptr) {
        _textureRect->set_modulate(_iconTint);
    }
}

Color DockPreviewButton::getEditorColor(const StringName &name, const StringName &themeType, const Color &fallback) {
    if (Engine::get_singleton()->is_editor_hint() && EditorInterface::get_singleton() != nullptr) {
        Ref<Theme> editorTheme = EditorInterface::get_singleton()->get_editor_theme();
        if (editorTheme.is_valid() && editorTheme->has_color(name, themeType)) {
            return editorTheme->get_color(name, themeType);
        }
    }

    return fallback;
}

void DockPreviewButton::calculateTextures() {
    switch (_iconType) {
        case IconType::Square:
            // The square background is drawn with a stylebox (see drawBackground)
            break;
        case IconType::Circle:
            set_texture_normal(_textureCircle);
            break;
        case IconType::CircleWithSign:
            set_texture_normal(_textureCircleWithSign);
            break;
    }
}

Ref<StyleBox> DockPreviewButton::getBackgroundStyle(DrawMode drawMode) {
    bool isPressed = drawMode == DrawMode::DRAW_PRESSED || drawMode == DrawMode::DRAW_HOVER_PRESSED;
    bool isHover = drawMode == DrawMode::DRAW_HOVER || drawMode == DrawMode::DRAW_HOVER_PRESSED;

    Color accentColor = getEditorColor("accent_color", "Editor", Color::html("#419bf9"));

    if (!_blackBackground) {
        if (Engine::get_singleton()->is_editor_hint() && EditorInterface::get_singleton() != nullptr) {
            Ref<Theme> editorTheme = EditorInterface::get_singleton()->get_editor_theme();
            StringName styleName = drawMode == DrawMode::DRAW_HOVER_PRESSED ? "hover_pressed" : (isPressed ? "pressed" : (isHover ? "hover" : "normal"));
            if (editorTheme.is_valid() && editorTheme->has_stylebox(styleName, "Button")) {
                return editorTheme->get_stylebox(styleName, "Button");
            }
        }
    }

    if (_flatStyle.is_null()) {
        _flatStyle = Ref<StyleBoxFlat>(memnew(StyleBoxFlat));
        _flatStyle->set_corner_radius_all(_blackBackground ? 6 : 3);
    }

    Color backgroundColor = _blackBackground ? Color(0, 0, 0, 1) : getEditorColor("dark_color_3", "Editor", Color(0.2f, 0.2f, 0.2f, 1));
    if (isHover) {
        backgroundColor = _blackBackground ? Color(0.15f, 0.15f, 0.15f, 1) : backgroundColor.lightened(0.2f);
    }
    if (isPressed && !_blackBackground) {
        backgroundColor = backgroundColor.lerp(accentColor, 0.35f);
    }

    _flatStyle->set_bg_color(backgroundColor);
    _flatStyle->set_border_width_all(isPressed ? 2 : 0);
    _flatStyle->set_border_color(accentColor);

    return _flatStyle;
}

void DockPreviewButton::drawBackground(DrawMode drawMode) {
    Rect2 rect = Rect2(Vector2(), get_size());
    draw_style_box(getBackgroundStyle(drawMode), rect);

    bool isPressed = drawMode == DrawMode::DRAW_PRESSED || drawMode == DrawMode::DRAW_HOVER_PRESSED;
    if (isPressed && !_blackBackground) {
        // Same accent outline the selected brushes have (the editor Button style has none)
        if (_outlineStyle.is_null()) {
            _outlineStyle = Ref<StyleBoxFlat>(memnew(StyleBoxFlat));
            _outlineStyle->set_draw_center(false);
            _outlineStyle->set_border_width_all(2);
            _outlineStyle->set_corner_radius_all(3);
        }
        _outlineStyle->set_border_color(getEditorColor("accent_color", "Editor", Color::html("#419bf9")));
        draw_style_box(_outlineStyle, rect);
    }

    if (_dimWhenInactive) {
        float opacity = isPressed ? 1.0f : (drawMode == DrawMode::DRAW_HOVER ? 0.9f : 0.7f);
        if (get_modulate().a != opacity) {
            set_modulate(Color(1, 1, 1, opacity));
        }
    }
}

void DockPreviewButton::setTextureColor(DrawMode drawMode) {
    // Frame colors come from the editor theme so the buttons follow it
    Color baseColor = getEditorColor("base_color", "Editor", Color::html("#00151F"));
    Color accentColor = getEditorColor("accent_color", "Editor", Color::html("#419bf9"));
    if (_blackBackground) {
        baseColor = Color(0, 0, 0, 1);
    }

    _normalColor = baseColor;
    _hoverColor = baseColor.lightened(0.3f);
    _pressedColor = accentColor;

    Color newColor = _normalColor;

    switch(drawMode) {
        case DrawMode::DRAW_NORMAL:
            newColor = _normalColor;
            break;
        case DrawMode::DRAW_HOVER:
            newColor = _hoverColor;
            break;
        case DrawMode::DRAW_PRESSED:
            newColor = _pressedColor;
            break;
        case DrawMode::DRAW_HOVER_PRESSED:
            newColor = _pressedColor;
            break;
        default:
            newColor = _normalColor;
            break;
    }

    Ref<Tween> tween = get_tree()->create_tween();
    tween->tween_property(this, "self_modulate", newColor, 0.1);
}

void DockPreviewButton::onPreviewThumbnailReady(const String path, const Ref<Texture2D> &preview, const Ref<Texture2D> &thumbnailPreview, const String resourceName) {
    if (preview == nullptr) {
        _label->set_text(resourceName);
    } else {
        _label->set_text("");
        setTextureImage(preview);
    }
}

void DockPreviewButton::onItemSelect() {
    if (!_onSelect.is_null()) {
        _onSelect.call();
    }
}

void DockPreviewButton::setTextureImage(const Ref<Texture2D> &toolImage) {
    _textureRect->set_texture(toolImage);
}

void DockPreviewButton::showMouseOver() {
    setTextureColor(DrawMode::DRAW_HOVER);
}

void DockPreviewButton::clearMouseOver() {
    setTextureColor(DrawMode::DRAW_NORMAL);
}

void DockPreviewButton::loadResourcePreview(const Ref<Resource> &resource) {
    // TODO : Find a way to load a preview at runtime, for the editor node
    if (Engine::get_singleton()->is_editor_hint()) {
        EditorInterface::get_singleton()->get_resource_previewer()->queue_edited_resource_preview(resource, this, "onPreviewThumbnailReady", resource->get_path().get_file());
    }
}
