use super::*;
use crate::field::Field;

/// Makes the list of the matters out of the names of their files.
macro_rules! matters {
    ($($name:ident: $file:ident,)*) => {
        #[derive(Clone, Copy, PartialEq, Debug)]
        #[repr(u8)]
        pub enum Matter {
            $($name,)*
        }

        /// All of them, in the order of the list.
        pub const MATTERS: &[Matter] = &[$(Matter::$name,)*];

        static NATURES: [Nature; MATTERS.len()] = [$($file::NATURE,)*];

        impl Matter {
            pub fn nature(self) -> &'static Nature {
                &NATURES[self as usize]
            }

            /// What a grain of it does in a step of the world.
            #[inline]
            pub fn step(self, field: &mut Field, at: usize) {
                match self {
                    $(Matter::$name => $file::step(field, at),)*
                }
            }
        }
    };
}

// A new matter is a file next to this one and a line here.
matters! {
    Air: air,
    Wall: wall,
    Stone: stone,
    Earth: earth,
    Grass: grass,
    Sand: sand,
    Water: water,
    Oil: oil,
    Lava: lava,
    Acid: acid,
    Fire: fire,
    Smoke: smoke,
    Steam: steam,
    Ice: ice,
    Wood: wood,
    Vine: vine,
    Powder: powder,
    Glass: glass,
    Lamp: lamp,
    Spring: spring,
}
