from typing import List, MutableMapping
from sys import stdout
from gtrpal.__init__ import *
import click
from click.testing import CliRunner
from importlib.metadata import entry_points




class GtrpalCommand(click.Command):
    registered_cmds = Hashtable()
    
    @staticmethod
    def cli_return_mode():
        set_log_level(LogSeverities.NONE)
    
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
        # register_cmd(self)
    
    def invoke(self, ctx: click.Context) -> Any:
        GtrpalCommand.cli_return_mode()
        
        begin_section(self.name)
        # if ctx:
        #     h2(f"<[{self.name}]: invoked by {ctx.info_name} with args: {ctx.args}")
        # else:
        #     h2(f"<[{self.name}]: invoked with no context")
            
        result = super().invoke(ctx)
        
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
        
        return result
        
        
def register_cmd(cmd: GtrpalCommand):
    GtrpalCommand.registered_cmds.add(cmd.name, cmd)
    

def parse_list_arg(arg: str) -> List[str]:
    if arg.startswith("'"):
        return arg.removeprefix("'").removesuffix("'").split(",")
    elif arg.startswith('"'):
        return arg.removeprefix('"').removesuffix('"').split(",")
    else:
        return arg.split(",")
    
def run_cmd(cmd_name, port=None, args=None, ctx=None, required=False, throw_on_error=True):
    log(f"looking for entry point: {cmd_name}")
    
    for entry in entry_points(group="console_scripts", name=cmd_name):
        log(f"found entry_point: {entry}")
        try:
            if port:
                mod_tokens = entry.module.split(".")
                mod_tokens = mod_tokens[:-1] + [port] + [f"{port}_{mod_tokens[-1]}"]
                port_mod = ".".join(mod_tokens)
                cmd_name = f"{port}_{entry.name}"
                log(f"looking for port command: {port_mod}.{cmd_name}")
                mod = __import__(port_mod, None, None, [cmd_name])
                cmd = mod.__getattribute__(cmd_name)
            else:
                log("looking for command: " + cmd_name)
                mod = __import__(entry.module, None, None, [entry.name])
                cmd = mod.__getattribute__(entry.name)
        except Exception as ex:
            if required:
                error(f"command module not found: {entry.module}")
                throw(ex)
            else:
                info(f"command module not found: {entry.module}")
            return False
    if cmd:
        cli = CliRunner(mix_stderr=False)
        if ctx:
            log(f"cmd {cmd_name} found, invoking with context: {ctx}")
            cmd_args = ctx.args
        else:
            log(f"cmd {cmd_name} found, invoking with args: {args}")
            cmd_args = args

        result = cli.invoke(cmd, args=cmd_args, env=os.environ, catch_exceptions=True, color=True)
        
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
        return True
    else:
        if required:
            throw(f"command {cmd_name} not found: {cmd_name}")
        else:
            info(f"command {cmd_name} not found: {cmd_name}")
            return False
        
        

if __name__ == "__main__":
    if len(sys.argv) < 2:
        # assume a debug run, use some default command/args
        info("no command specified, using default command: post_build")
        run_cmd("post_build", args=["--port=esp32"])
    else:
        run_cmd(get_arg(0), args=get_args(1))
