from typing import List, MutableMapping
from sys import stdout
from tyos.__init__ import *
import click
from click.testing import CliRunner, Result
from importlib.metadata import entry_points
import shlex


class CmdResult:
    def __init__(self, exit_code, stdout, stderr, exception, exc_info):
        self.exit_code = exit_code
        self.stdout = stdout
        self.stderr = stderr
        self.exception = exception

class GtrpalCommand(click.Command):
    registered_cmds = Hashtable()
    __default_cli_return_mode = False
    __revert_log_level = None
    
    @staticmethod
    def default_cli_return_mode(default_enable: bool = True):
        GtrpalCommand.__default_cli_return_mode = default_enable
        
    @staticmethod
    def cli_return_mode(enable: bool = None):
        if enable is None:
            enable = GtrpalCommand.__default_cli_return_mode
            
        if enable:
            GtrpalCommand.__revert_log_level = log_threshold
            set_log_level(LogSeverities.NONE)
        else:
            set_log_level(GtrpalCommand.__revert_log_level if GtrpalCommand.__revert_log_level else LogSeverities.INFO)
    
    def __init__(self,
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
        self.__cli_return_mode = None
        # register_cmd(self)
    
    def invoke(self, ctx: click.Context) -> Any:
        GtrpalCommand.cli_return_mode(self.__cli_return_mode)
        
        begin_section(self.name)
        # if ctx:
        #     h2(f"<[{self.name}]: invoked by {ctx.info_name} with args: {ctx.args}")
        # else:
        #     h2(f"<[{self.name}]: invoked with no context")
            
        result = super().invoke(ctx)
        ctx.obj = result
        # if result:
        #     h2(f"[{self.name}]>: finished with code {result.exit_code}")
        # else:
        #     h2(f"[{self.name}]>: finished with no result")

        end_section(self.name)
        
        return result


class CliReturnCommand(GtrpalCommand):
    """ A command that returns a single result back to the CLI
        Logging is disabled so that the only output to stdout is the return value
    """
    def invoke(self, ctx: click.Context) -> Any:
        GtrpalCommand.cli_return_mode()
        
        result = super().invoke(ctx)
        
        stdout.write(f"{result}")
        ctx.obj = result
        
        return result
        
        
def register_cmd(cmd: GtrpalCommand):
    GtrpalCommand.registered_cmds.add(cmd.name, cmd)
    

def parse_list_arg(arg: str) -> List[str]:
    if not arg:
        return []
    if arg.startswith("'"):
        return arg.removeprefix("'").removesuffix("'").split(",")
    elif arg.startswith('"'):
        return arg.removeprefix('"').removesuffix('"').split(",")
    else:
        return arg.split(",")

    
def run_cmd(cmd_name, port=None, ord_args: list[str] | None=None, named_args: list[tuple[str, str]] | None=None, 
            ctx: click.Context | None=None, required=False, cli_mode=True, throw_on_error=True):
    log(f"looking for entry point: {cmd_name}")
    cmd: GtrpalCommand = None
    
    if port:
        cmd_name = f"{port}_{cmd_name}"
    
    for entry in entry_points(group="console_scripts", name=cmd_name):
        log(f"found entry_point: {entry}")
        try:
            fn = entry.value.split(":")[-1]
            # if port:
            #     mod_tokens = entry.module.split(".")
            #     mod_tokens = mod_tokens[:-1] + [port] + [f"{port}_{mod_tokens[-1]}"]
            #     port_mod = ".".join(mod_tokens)
            #     cmd_name = f"{port}_{entry.name}"
            #     log(f"looking for port command: {port_mod}.{cmd_name}")
            #     mod = __import__(port_mod, None, None, [cmd_name])
            #     cmd = mod.__getattribute__(fn)
            # else:
            log("looking for command: " + cmd_name)
            mod = __import__(entry.module, None, None, [fn])
            cmd = mod.__getattribute__(fn)
        except Exception as ex:
            if required:
                error(f"command module not found: {entry.module}")
                throw(ex)
            else:
                info(f"command module not found: {entry.module}")
            return False
    
    retval = None

    if cmd:
        cli = CliRunner(mix_stderr=False)
        cmd_args = []
        result = None
        
        if ctx:
            log(f"cmd {cmd_name} found, invoking with context: {ctx}")
            cmd_args = ctx.args
        elif named_args:
            log(f"cmd {cmd_name} found, invoking with named args: {named_args}")
            cmd_args = []
            for arg in named_args:
                log(f"named arg: {arg}")
                cmd_args.append(f"{arg[0]}={arg[1]}")
        elif ord_args:
            log(f"cmd {cmd_name} found, invoking with ordinal args: {ord_args}")
            i = 0
            cmd_args = ord_args
            # for param in cmd.params:
            #     if isinstance(param, click.Option):
            #         if len(ord_args) > i:
            #             val = ord_args[i]
            #         else:
            #             val = param.default
            #         cmd_args.append(f"--{param.name}={val}")
            #         info(f"adding option: {param.name}={val}")
            #         i += 1
            #         # cmd_args.append(param.opts[0])
            #         # cmd_args.append(val)
            #     else:
            #         warn(f"skipping non-option param: {param}")
            
        try:
            if cli_mode:
                info(f"invoking cmd {cmd_name} in cli_mode")
                result = cli.invoke(cmd, args=cmd_args, env=os.environ, catch_exceptions=True, color=True, standalone_mode=False)
            else:
                info(f"invoking cmd {cmd_name} in std_mode")
                result = cmd.main(cmd_args, standalone_mode=False)
                
                if result:
                    if result.exit_code == 0:
                        info(f"{cmd_name} exited normally with code 0")
                    else:
                        error(f"{cmd_name} exited with code: {result.exit_code}")
                    
                    indent(1)
                    if result.stdout:
                        log(result.stdout)
                    if result.stderr:
                        log(result.stderr, color=AnsiColors.RED, io=sys.stderr)
                    indent(-1)
                    
                    if result.exit_code != 0 and throw_on_error:
                        if result.exc_info:
                            throw(result.exc_info[1], trace=result.exc_info[2])
                        elif result.exception:
                            throw(result.exception)
                        else:
                            throw(f"{cmd_name} failed with code: {result.exit_code}")
                else:
                    error(f"{cmd_name} finished with no result")
        except Exception as ex:
            error(f"{cmd_name} failed with exception: {ex}")
            # throw(ex)
        finally:
            info(f"finished running command: {cmd_name}, result={result}")
            
            if result and isinstance(result, Result):
                if result.exception:
                    error(f"unhandled exception in command: {cmd_name}\n{result.exception}", result.exc_info[1])
                if result.stdout:
                    log(result.stdout)
                if result.stderr:
                    log(result.stderr, color=AnsiColors.RED, io=sys.stderr)
                    
                retval = result.return_value
            else:        
                retval = result if result else True
    else:
        if required:
            error(f"command {cmd_name} not found: {cmd_name}")
            retval =  False
        else:
            info(f"command {cmd_name} not found: {cmd_name}")
            retval =  False
    
    return retval
        
        

if __name__ == "__main__":
    GtrpalCommand.default_cli_return_mode(False)
    if len(sys.argv) < 2:
        # assume a debug run, use some default command/args
        info("no command specified, using default command: post_build")
        run_cmd("post_config", ord_args=["--port=esp32"])
    else:
        if arg_count() == 2:
            info(f"got 1 arg: {get_arg(1)} attempting to split")
            split_args = shlex.split(get_arg(1))
            # split_args=get_arg(1).split(" ")
            info(f"split args: {split_args}")
            run_cmd(get_arg(0), ord_args=split_args)
        else:
            info(f"arg_count={arg_count()}, not splitting")
            run_cmd(get_arg(0), ord_args=get_args(1))