from __init__ import *
from gen_config import gen_build_config_out



h1("POST_CONFIG.py STARTING")


if __name__ == "__main__":
    run_tool(gen_build_config_out,
            log_file=LOG_DUMP_FILE,
            err_file=ERR_DUMP_FILE)


h1("POST_CONFIG.py FINISHED")

