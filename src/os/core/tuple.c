#include "t3/core.h"

// IMPL_TUPLE(2);

// tuple2_t tuple2(datatype_t datatype, void *a, void *b) {
//     tuple2_t tuple = {0};
//     tuple2_init(&tuple, datatype, a, b);
//     return tuple;
// }

// code_t tuple2_init(tuple2_t *tuple, datatype_t datatype, void *a, void *b) {
//     validatecs(tuple != NULL, CODE_NULL_REF, "tuple2_init: tuple is null");

//     tuple->datatype = datatype;
//     if (datatype_is_null(datatype)) {
//         tuple->values[0].ptr = NULL;
//         tuple->values[1].ptr = NULL;
//     } else if (datatype_is_ptr(datatype)) {
//         tuple->values[0].ptr = a;
//         tuple->values[1].ptr = b;
//     } else if (datatype_is_bool(datatype)) {
//         tuple->values[0].bit = *(bool *)&a;
//         tuple->values[1].bit = *(bool *)&b;
//     } else if (datatype_is_str(datatype)) {
//         tuple->values[0].str = (char_t *)a;
//         tuple->values[1].str = (char_t *)b;
//     } else if (datatype_is_int(datatype)) {
//         len_t size = datatype_get_size(datatype, 0, NULL);
//         if (size == 1) {
//             if (datatype_is_signed(datatype)) {
//                 tuple->values[0].i8 = (int8_t)a;
//                 tuple->values[1].i8 = (int8_t)b;
//             } else {
//                 tuple->values[0].u8 = (uint8_t)a;
//                 tuple->values[1].u8 = (uint8_t)b;
//             }
//         } else if (size == 2) {
//             if (datatype_is_signed(datatype)) {
//                 tuple->values[0].i16 = (int16_t)a;
//                 tuple->values[1].i16 = (int16_t)b;
//             } else {
//                 tuple->values[0].u16 = (uint16_t)a;
//                 tuple->values[1].u16 = (uint16_t)b;
//             }

//         } else if (size == 4) {
//             if (datatype_is_signed(datatype)) {
//                 tuple->values[0].i32 = (int32_t)a;
//                 tuple->values[1].i32 = (int32_t)b;
//             } else {
//                 tuple->values[0].u32 = (uint32_t)a;
//                 tuple->values[1].u32 = (uint32_t)b;
//             }
//         } else if (size == 8) {
//             if (datatype_is_signed(datatype)) {
//                 tuple->values[0].i64 = *(int64_t *)&a;
//                 tuple->values[1].i64 = *(int64_t *)&b;
//             } else {
//                 tuple->values[0].u64 = *(uint64_t *)&a;
//                 tuple->values[1].u64 = *(uint64_t *)&b;
//             }
//         } else {
//             return error(CODE_INVALID_DATATYPE, "tuple2: invalid size for datatype=%i", datatype);
//         }
//     } else if (datatype_is_decimal(datatype)) {
//         len_t size = datatype_get_size(datatype, 0, NULL);
//         if (size == 4) {
//             tuple->values[0].f32 = *(float *)&a;
//             tuple->values[1].f32 = *(float *)&b;
//         } else if (size == 8) {
//             tuple->values[0].f64 = *(double *)&a;
//             tuple->values[1].f64 = *(double *)&b;
//         } else {
//             return error(CODE_INVALID_DATATYPE, "tuple2: invalid size for datatype=%i", datatype);
//         }
//     }

//     tuple->a = &tuple->values[0];
//     tuple->b = &tuple->values[1];

//     return CODE_SUCCESS;
// }












// IMPL_TUPLE(2);
// TODO: this is the output of the macro above, which does not compile unless it is copied out of the macro and pasted here.
// figure out why...
tuple2_t tuple2(datatype_t datatype, void *a, void *b)
{
    tuple2_t tuple = {0};
    tuple2_init(&tuple, datatype, a, b);
    return tuple;
}
code_t tuple2_init(tuple2_t *tuple, datatype_t datatype, void *value_a, void *value_b)
{
    if (!(tuple != ((void *)0)))
        return error(CODE_NULL_REF, "tuple##_len##_t_init: tuple is null");
    tuple->datatype = datatype;
    tuple->len = 2;
    for (int i = 0; i < 2; i++)
    {
        tuple->values[i].ptr = ((void *)0);
    }
    if (datatype_is_ptr(datatype))
    {
        tuple->values[0].ptr = (void *)value_a;
        tuple->a = &tuple->values[0];
        tuple->values[1].ptr = (void *)value_b;
        tuple->b = &tuple->values[1];
        ;
    }
    else if (datatype_is_str(datatype))
    {
        tuple->values[0].str = (char *)value_a;
        tuple->a = &tuple->values[0];
        tuple->values[1].str = (char *)value_b;
        tuple->b = &tuple->values[1];
        ;
    }
    else if (datatype_is_bool(datatype))
    {
        tuple->values[0].bit = *(_Bool *)value_a;
        tuple->a = &tuple->values[0];
        tuple->values[1].bit = *(_Bool *)value_b;
        tuple->b = &tuple->values[1];
        ;
    }
    else if (datatype_is_int(datatype))
    {
        len_t size = datatype_get_size(datatype, 0, ((void *)0));
        if (size == 1)
        {
            if (datatype_is_signed(datatype))
            {
                tuple->values[0].i8 = *(int8_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].i8 = *(int8_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
            else
            {
                tuple->values[0].u8 = *(uint8_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].u8 = *(uint8_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
        }
        else if (size == 2)
        {
            if (datatype_is_signed(datatype))
            {
                tuple->values[0].i16 = *(int16_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].i16 = *(int16_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
            else
            {
                tuple->values[0].u16 = *(uint16_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].u16 = *(uint16_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
        }
        else if (size == 4)
        {
            if (datatype_is_signed(datatype))
            {
                tuple->values[0].i32 = *(int32_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].i32 = *(int32_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
            else
            {
                tuple->values[0].u32 = *(uint32_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].u32 = *(uint32_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
        }
        else if (size == 8)
        {
            if (datatype_is_signed(datatype))
            {
                tuple->values[0].i64 = *(int64_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].i64 = *(int64_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
            else
            {
                tuple->values[0].u64 = *(uint64_t *)value_a;
                tuple->a = &tuple->values[0];
                tuple->values[1].u64 = *(uint64_t *)value_b;
                tuple->b = &tuple->values[1];
                ;
            }
        }
        else
        {
            return error(CODE_INVALID_DATATYPE, "tuple##_len##: invalid size for datatype=%i", datatype);
        }
    }
    else if (datatype_is_decimal(datatype))
    {
        len_t size = datatype_get_size(datatype, 0, ((void *)0));
        if (size == 4)
        {
            tuple->values[0].f32 = *(float *)value_a;
            tuple->a = &tuple->values[0];
            tuple->values[1].f32 = *(float *)value_b;
            tuple->b = &tuple->values[1];
            ;
        }
        else if (size == 8)
        {
            tuple->values[0].f64 = *(double *)value_a;
            tuple->a = &tuple->values[0];
            tuple->values[1].f64 = *(double *)value_b;
            tuple->b = &tuple->values[1];
            ;
        }
        else
        {
            return error(CODE_INVALID_DATATYPE, "tuple##_len##: invalid size for datatype=%i", datatype);
        }
    }
    return CODE_SUCCESS;
}
