/// What keeps [`Integer`](crate::Integer) and [`ModPow`](crate::ModPow) to
/// the primitive integers: a supertrait no other crate can name, so none can
/// implement either.
pub trait Sealed {}

macro_rules! impl_sealed {
    ($($t:ty),+) => {
        $(impl Sealed for $t {})+
    };
}

impl_sealed!(
    i8, i16, i32, i64, i128, isize, u8, u16, u32, u64, u128, usize
);
