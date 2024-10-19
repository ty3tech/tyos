from gtrpal.esp32.__init__ import *
import click
from typing import List, Optional, MutableMapping, Any, Callable
from gtrpal.port import PortCommand

PORT_NAME = "esp32"

__port_cmds = Hashtable()


class Esp32Command(PortCommand):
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
        super().__init__(PORT_NAME, name, context_settings, callback, params, help, epilog, short_help, 
                        options_metavar, add_help_option, no_args_is_help, hidden, deprecated)
        __port_cmds.add(self.name, self)


def get_port_cmd(name: str) -> PortCommand:
    return __port_cmds.get(name)