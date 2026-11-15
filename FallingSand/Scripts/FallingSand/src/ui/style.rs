use bamboo::{FontHandle, UI};
use pandaui::*;

pub const PLATE: Color = Color::new(0.09, 0.08, 0.13, 0.8);
pub const EDGE: Color = Color::new(1.0, 0.93, 0.77, 0.22);
pub const TEXT: Color = Color::new(1.0, 0.95, 0.86, 1.0);
pub const FAINT: Color = Color::new(0.79, 0.73, 0.65, 1.0);
pub const DARK: Color = Color::new(0.11, 0.1, 0.15, 1.0);
pub const ACCENT: Color = Color::new(1.0, 0.7, 0.28, 1.0);
pub const WATER: Color = Color::new(0.35, 0.66, 1.0, 1.0);
pub const GOOD: Color = Color::new(0.55, 0.89, 0.42, 1.0);

/// How everything of the interface looks.
#[derive(Clone, Copy)]
pub struct Style {
    pub font: FontHandle,
}

impl Style {
    pub fn label(&self, text: &str, size: f32, color: Color) -> Label {
        let label = Label::with_text(text);
        label.set_font(self.text(size));
        label.set_text_color(&color.into());
        label.set_number_of_lines(0);
        label
    }

    /// A button on a dark plate.
    pub fn button(&self, title: &str) -> Button {
        let button = Button::with_title(title);
        button.set_appearance(&self.look(PLATE, TEXT));
        button
    }

    /// The button that is meant to be pressed.
    pub fn main_button(&self, title: &str) -> Button {
        let button = Button::with_title(title);
        button.set_appearance(&self.look(ACCENT, DARK));
        button
    }

    /// A dark ground for what is written over the world.
    pub fn plate(&self, view: &View) {
        view.set_background_color(&PLATE.into());
        view.layer().set_corner_radius(4.0);
        view.layer().set_border_width(1.0);
        view.layer().set_border_color(&EDGE.into());
        view.layout().set_padding(14.0);
    }

    /// The looks of a button in all of its states.
    pub fn look(&self, ground: Color, title: Color) -> ButtonAppearance {
        let mut look = Button::default_appearance(ButtonStyle::Neutral);
        look.normal = state(ground, EDGE, title);
        look.hovered = state(ground, ACCENT, title);
        look.focused = state(ground, ACCENT, title);
        look.highlighted = state(ACCENT, ACCENT, DARK);
        look.font = self.text(21.0);
        look.padding = EdgeInsets::new(0.0, 14.0, 0.0, 14.0);
        look.min_height = 38.0;
        look.corner_radius = 4.0.into();
        look.border_width = 1.0;
        look
    }

    fn text(&self, size: f32) -> Font {
        UI::font(self.font, size, FontWeight::Regular)
    }
}

fn state(ground: Color, edge: Color, title: Color) -> ButtonAppearanceState {
    ButtonAppearanceState {
        layer: LayerStyle::with_background_border(&ground.into(), &edge.into()),
        title_color: title.into(),
    }
}
