#include "t3/modules/menu/module.h"
#include "t3/core/bin.h"
#include "t3/core/time.h"
#include "t3/serialization.h"
#include "t3/sys/messages.h"
#include "t3/sys/comm.h"


serializer_t __serializer = {0};
stream_t __stream = {0};

byte_t __rx_buf[1024] = {0};
byte_t __tx_buf[1024] = {0};

syscomm_msg_get_props_t __msg = {0};


#define MSG_BUF_SIZE 256
#define MSG_WRAPPER_DATATYPE DATATYPE_UINT32
const static id32_t __magic_header = 0x97b3e6f2;
const static id32_t __magic_footer = 0x3b94d5a7;
#define MSG_WRAPPER_SIZE (sizeof(__magic_header) + sizeof(__magic_footer))
#define MSG_START_OFFSET 0


static serialized_field_t __msg_header_field = { .name = "__head__", .type = MSG_WRAPPER_DATATYPE, .size = sizeof(__magic_header), .len = 1, .pvalue = (void*)&__magic_header };
static serialized_field_t __msg_footer_field = { .name = "__foot__", .type = MSG_WRAPPER_DATATYPE, .size = sizeof(__magic_footer), .len = 1, .pvalue = (void*)&__magic_footer };
static serialized_fields_t __syscomm_msg_fields = {
    .fields = (serialized_field_t[]) {
        { .name = "src_sys_id", .type = DATATYPE_UINT32, .size = sizeof(system_id_t), .len = 1, .pvalue = NULL },
        { .name = "dst_sys_id", .type = DATATYPE_UINT32, .size = sizeof(system_id_t), .len = 1, .pvalue = NULL },
        { .name = "id", .type = DATATYPE_UINT32, .size = sizeof(syscomm_msg_id_t), .len = 1, .pvalue = NULL },
        { .name = "type", .type = DATATYPE_UINT32, .size = sizeof(syscomm_msg_type_t), .len = 1, .pvalue = NULL },
        { .name = "timestamp", .type = DATATYPE_UINT64, .size = sizeof(ticks_t), .len = 1, .pvalue = NULL },
        { .name = "is_response", .type = DATATYPE_BOOL, .size = sizeof(bool), .len = 1, .pvalue = NULL },
    },
    .count = 6,
};

static inline serialized_fields_t *__syscomm_msg_get_fields(syscomm_msg_t *msg) {
    __syscomm_msg_fields.fields[0].pvalue = &msg->src_sys_id;
    __syscomm_msg_fields.fields[1].pvalue = &msg->dst_sys_id;
    __syscomm_msg_fields.fields[2].pvalue = &msg->id;
    __syscomm_msg_fields.fields[3].pvalue = &msg->type;
    __syscomm_msg_fields.fields[4].pvalue = &msg->timestamp;
    __syscomm_msg_fields.fields[5].pvalue = &msg->is_response;
    return &__syscomm_msg_fields;
}

static bool __validate(code_t code) {
    if (code != CODE_SUCCESS) {
        error(code, "syscomm error, code=%i", code);
        return false;
    } else {
        return true;
    }
}



static len_t __calc_msg_size(runtime_info_t *runtime, syscomm_msg_t *msg) {
    len_t size = MSG_WRAPPER_SIZE + serialized_fields_size(&__syscomm_msg_fields);

    size += serialized_fields_size(runtime->serializable.get_fields(msg));

    debug("calculated msg type=%i, size=%i", SYSCOMM_MSG_GET_PROPS, size);
    return size;
}

static code_t __serialize_msg(syscomm_msg_t *msg) {
    runtime_info_t *runtime = &syscomm_msg_get_props_runtime;

    serializer_begin_write(&__serializer, __calc_msg_size(runtime, msg));
    // serializer_write(serializer, "__head__", DATATYPE_UINT32, &__magic_header, sizeof(__magic_header), 1);
    serializer_write_field(&__serializer, &__msg_header_field);
    serializer_write_fields(&__serializer, __syscomm_msg_get_fields(msg));

    serialized_fields_t *fields = runtime->serializable.get_fields(msg);
    serializer_write_fields(&__serializer, fields);
    
    serializer_write_field(&__serializer, &__msg_footer_field);
    // serializer_write(serializer, "__end__", DATATYPE_UINT32, &__magic_footer, sizeof(__magic_footer), 1);

    return serializer_end_write(&__serializer);
}



static code_t __async_read_field(serializer_t *serializer, serialized_field_t *field) {
    // debug("__async_read_field: type=%i, name=%s", field->type, field->name);

    if (field->name == __msg_header_field.name) {
        id32_t header = (id32_t)*(unsigned int*)field->pvalue;
        debug("verifying magic header %x == %x", header, __magic_header);
        if (header != __magic_header) {
            return error(CODE_INVALID_DATA, "syscomm message missing or invalid magic header: %x != %x", header, __magic_header);
        }
    } else if (field->name == "type") {
        syscomm_msg_type_t type = (syscomm_msg_type_t)*(ptr_t)field->pvalue;
        if (type != SYSCOMM_MSG_GET_PROPS) {
            return error(CODE_INVALID_DATA, "msg has unregistered type code: %i", type);
        }

        runtime_info_t *runtime = &syscomm_msg_get_props_runtime;

        syscomm_msg_t *msg = serializer_get_obj(serializer, MSG_START_OFFSET);
        if (runtime->reset != NULL) {
            runtime->reset(msg);
        }
        serialized_fields_t *impl_fields = runtime->serializable.get_fields(msg);
        if (!__validate(serializer_read_fields(serializer, impl_fields))) {
            return CODE_ERROR;
        }

        if (!__validate(serializer_read_field(serializer, &__msg_footer_field))) {
            return CODE_ERROR;
        }
    } else if (field->name == __msg_footer_field.name) {
        id32_t footer = (id32_t)*(unsigned int*)field->pvalue;
        if (footer != __magic_footer) {
            return error(CODE_INVALID_DATA, "syscomm message missing or invalid magic footer: %x != %x", footer, __magic_footer);
        } else {
            // TODO: trigger end of msg read
            serializer_finish_job(serializer, &__serializer.rx_job);
        }
    }
    return CODE_SUCCESS;
}

static void __on_async_read_field(void *sender, void *args) {
    serializer_t *serializer = (serializer_t*)sender;
    serialized_field_t *field = (serialized_field_t*)args;

    code_t result = __async_read_field(serializer, field);

    if (result != CODE_SUCCESS) {
        // cancel serializer rx_job?
        serializer_cancel_job(serializer, &__serializer.rx_job);
    }
}

static code_t __deserialize_msg() {
    if (__serializer.state == SERIALIZER_STATE_IDLE) {
        debug("beginning async syscomm msg read");
        
        // syscomm_msg_t *msg = &__receive_head;
        syscomm_msg_t *msg = serializer_get_obj(&__serializer, MSG_START_OFFSET);
 
        if (!__validate(serializer_begin_read(&__serializer)) ||
            !__validate(serializer_read_field(&__serializer, &__msg_header_field)) ||
            !__validate(serializer_read_fields(&__serializer, __syscomm_msg_get_fields(msg)))) {
            return CODE_ERROR;
        }
    }
    
    return serializer_continue_read(&__serializer);
}


static void __on_serializer_job_finished(void *sender, void *args) {
    serializer_t *serializer = (serializer_t*)sender;
    syscomm_msg_t *msg = serializer_get_obj(&__serializer, MSG_START_OFFSET);
    debug("serializer rx_job finished, job_id=%i, size=%i", serializer->rx_job.id, serializer->rx_job.size);
    syscomm_msg_received(&sys.comm, msg);
    serializer_reset_job(&__serializer, &__serializer.rx_job);
}

static void __get_props_msg_handler(void *sender, void *args) {
    syscomm_msg_get_props_t *msg = (syscomm_msg_get_props_t *)args;
    if (msg->base.is_response) {
        debug("get props response received, count=%i", msg->prop_count);
    }
}

prop_group_t __prop_group = {0};
float speed = 0.0;
float depth = 0.0;
float level = 0.0;

void test_serializer() {
    prop_group_init(&__prop_group, "test", NULL);
    prop_group_create_prop(&__prop_group, "speed", DATATYPE_FLOAT32, &speed, prop_getter_default, prop_setter_default);
    prop_group_create_prop(&__prop_group, "depth", DATATYPE_FLOAT32, &depth, prop_getter_default, prop_setter_default);
    prop_group_create_prop(&__prop_group, "level", DATATYPE_FLOAT32, &level, prop_getter_default, prop_setter_default);
    
    bin_stream_init(&__stream, bytes_alloc(512), NULL, DATABOUNDS_ERROR);
    serializer_init(&__serializer, bytes_alloc(512), &__stream, &__stream);

    __serializer.is_async = true;
    event_subscribe(&__serializer.on_async_read_field, &__on_async_read_field);
    event_subscribe(&__serializer.on_job_finished, &__on_serializer_job_finished);

    syscomm_reg_msg_handler(&SYSCOMM_MSG_GET_PROPS, &__get_props_msg_handler);

    syscomm_msg_get_props_req_init(&__msg);
    syscomm_msg_get_props_rsp(&__msg);

    __serialize_msg(&__msg.base);

    void *ptr;
    __stream.seek(&__stream, 0, ptr);

    __deserialize_msg();
}