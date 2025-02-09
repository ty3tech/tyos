from logging import fatal
from typing import List, MutableMapping
from gtrpal.__init__ import *
from gtrpal.cmd import GtrpalCommand, run_cmd
import click
from click.testing import Result

__port_cmds = Hashtable()


class PortCommand(GtrpalCommand):
    def __init__(self,
        port: str,
        name: Optional[str],
        context_settings: Optional[MutableMapping[str, Any]] = None,
        callback: Optional[Callable[..., Any]] = None,
        params: Optional[List[click.Parameter]] = None,
        help: Optional[str] = None,
        epilog: Optional[str] = None,
        short_help: Optional[str] = None,
        options_metavar: Optional[str] = "[OPTIONS]",
        add_help_option: bool = True,
        no_args_is_help: bool = False,
        hidden: bool = False,
        deprecated: bool = False,):
        super().__init__(name, context_settings, callback, params, help, epilog, short_help, 
                        options_metavar, add_help_option, no_args_is_help, hidden, deprecated)
        self.port = port
        __port_cmds.add(self.name, self)
    
    def invoke(self, ctx: click.Context) -> Any:
        h2(f"running port command: {self.name}")
        result = super().invoke(ctx)
        h2(f"port command finished: {self.name}")
        
        return result
        

def run_port_command(port, ctx: click.Context, required=False, cli_mode=True):
    # TODO: implement as click commands
    frame = inspect.stack()[1]
    cmd_name = frame.function
    del ctx.params["port"]
    return run_cmd(cmd_name, port=port, required=required, cli_mode=cli_mode, ctx=ctx)
    
    # try:
    #     frame = inspect.stack()[1]
    #     cmd_name = frame.function
    #     run_cmd(cmd_name, port=port, ctx=ctx)
                
    #     cmd_name = f"{port}_{cmd_name}"
    #     if __port_cmds.contains(cmd_name):
    #         cmd = __port_cmds.get(cmd_name)
    #     else:
    #         mod = __import__(f"gtrpal.{port}.{port}_{port}", None, None, ["get_port_cmd"])
    #         cmd = mod.get_port_cmd(cmd_name)
    # except ImportError as ex:
    #     error(f"port command module not found: {cmd_name}")
    
    # if cmd:
    #     result = cmd.invoke(ctx)
    #     return result if result else True
    # else:
    #     if required:
    #         fatal(f"port command not found: {cmd_name}")
    #     else:
    #         info(f"port command not found: {cmd_name}")
    #         return False


def run_port_script(port, script_name, *args, required=False) -> Result | bool:
    port_cmd_file = GTRPAL_PY_DIR[f"{port}/{port}_{script_name}.py"]
    if port_cmd_file.exists:
        log(f"running port script: {port_cmd_file.name}")
        # Popen(["python3", port_cfg_file.absolute], stdout=PIPE, stderr=STDOUT).wait()
        return run_cmd(["python", "-Xfrozen_modules=off", port_cmd_file.absolute] + list(args), required=required)
    else:
        if required:
            fatal(f"port script not found: {port_cmd_file.name}")
        else:
            info(f"port script not found: {port_cmd_file.name}")
        return False
