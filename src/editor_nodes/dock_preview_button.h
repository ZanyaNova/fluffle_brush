#ifndef DOCK_PREVIEW_BUTTON_H
#define DOCK_PREVIEW_BUTTON_H

#include <godot_cpp/classes/texture_button.hpp>
#include <godot_cpp/classes/margin_container.hpp>
#include <godot_cpp/classes/texture_rect.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/style_box_flat.hpp>

using namespace godot;

class DockPreviewButton : public TextureButton {
    GDCLASS(DockPreviewButton, TextureButton);

public:
    enum IconType {
        Square = 1,
        Circle = 2,
        CircleWithSign = 3
    };

private:
    Color _normalColor = Color();
    Color _hoverColor = Color();
    Color _pressedColor = Color();
    MarginContainer *_marginContainer = nullptr;
    TextureRect *_textureRect = nullptr;
    Label *_label = nullptr;
    Ref<Texture2D> _textureSquare = nullptr;
    Ref<Texture2D> _textureCircle = nullptr;
    Ref<Texture2D> _textureCircleWithSign = nullptr;

    Ref<StyleBoxFlat> _flatStyle = nullptr;
    bool _blackBackground = false;
    bool _dimWhenInactive = false;
    Ref<StyleBoxFlat> _outlineStyle = nullptr;
    Color _iconTint = Color(1, 1, 1, 1);

    Ref<Texture2D> _buttonImage = nullptr;
    IconType _iconType = IconType::Square;
    int _margin = 0;
    String _text = "";
    Callable _onSelect = Callable();

    void calculateTextures();
    void setTextureColor(DrawMode drawMode);
    void drawBackground(DrawMode drawMode);
    Ref<StyleBox> getBackgroundStyle(DrawMode drawMode);
    void onPreviewThumbnailReady(const String path, const Ref<Texture2D> &preview,  const Ref<Texture2D> &thumbnailPreview, const String resourceName);

protected:
    static void _bind_methods();
    void _notification(const int what);

public:
    DockPreviewButton();
    ~DockPreviewButton();

    void _ready() override;

    Ref<Texture2D> get_buttonImage() const;
    void set_buttonImage(const Ref<Texture2D> &value);

    void set_iconType(const IconType value);
    void set_margin(const int value);
    void set_text(const String value);
    void set_onSelect(const Callable value);
    // Brush previews: black rounded background (they are masks and need the contrast) instead of the editor theme look
    void set_blackBackground(const bool value);
    // Draws the button at reduced opacity unless it is pressed (or hovered)
    void set_dimWhenInactive(const bool value);
    // Modulate applied to the image drawn over the background
    void set_iconTint(const Color value);

    // Colors/styles from the editor theme, fallback when running outside of the editor
    static Color getEditorColor(const StringName &name, const StringName &themeType, const Color &fallback);

    void onItemSelect();
    void setTextureImage(const Ref<Texture2D> &toolImage);
    void showMouseOver();
    void clearMouseOver();
    void loadResourcePreview(const Ref<Resource> &resource);
};
#endif