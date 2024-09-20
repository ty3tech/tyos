// #include "t3/sys/messages/enum_ctrls.h"



// static serialized_fields_t __msg_fields = {
//     .fields = (serialized_field_t[]) {
//         { .name = "ctrl_info_cnt", .type = DATATYPE_INT, .size = sizeof(int), .len = 0, .pvalue = NULL },
//         { .name = "ctrl_info", .type = DATATYPE_OBJECT, .size = sizeof(ctrl_info_t), .len = 0, .pvalue = NULL },
//     },
//     .count = 1,
// };

// static len_t __calc_size(void *impl) {
//     syscomm_msg_enum_ctrls_t *self = (syscomm_msg_enum_ctrls_t *)impl;
//     len_t size = sizeof(syscomm_msg_enum_ctrls_t);
//     int i;

//     for (i = 0; i < self->ctrl_info_cnt; i++) {
//         size += sizeof(ctrl_info_t);
//     }

//     return size;
// }

// static serialized_fields_t *__get_fields(void *msg) {
//     syscomm_msg_enum_ctrls_t *self = (syscomm_msg_enum_ctrls_t*)msg;
//     __msg_fields.fields[0].pvalue = &self->ctrl_info_cnt;
//     __msg_fields.fields[1].pvalue = &self->ctrl_info;
//     __msg_fields.fields[1].len = self->ctrl_info_cnt;
//     return &__msg_fields;
// }

// static void __dispose(void *msg) {
// }

// runtime_info_t syscomm_msg_enum_ctrls_runtime = {
//     .type_size = sizeof(syscomm_msg_enum_ctrls_t),
//     .calc_size = &__calc_size,
//     .disposable = {
//         .dispose = &__dispose,
//     },
//     .serializable = {
//         .get_fields = &__get_fields,
//         .on_deserialized = NULL,
//     }
// };

// static syscomm_msg_def_t __msg_def = {
//     .msg_type = &SYSCOMM_MSG_ENUM_CTRLS,
//     .runtime = &syscomm_msg_enum_ctrls_runtime
// };


// static __attribute__((constructor)) void __syscomm_msg_reg(void*)) {
//     syscomm_msg_register_def(&__msg_def);
// }
// STARTUP_TASK(__syscomm_msg_reg, 250, NULL)

// void syscomm_msg_enum_ctrls_init(syscomm_msg_enum_ctrls_t *self, 
//     ctrl_id_t ctrl_info_cnt, ctrl_info_t *fields) {
//     syscomm_msg_init(&self->base, SYSCOMM_MSG_ENUM_CTRLS);
//     self->ctrl_info_cnt = ctrl_info_cnt;
//     self->ctrl_info = fields;
// }
