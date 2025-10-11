from tyos.__init__ import *
from tyos.cmd import run_cmd
from tyos.cmd import GtrpalCommand
from click.testing import Result




class BoardCode(dict):
    def __init__(self, board_code: str, tokens: list[str] = None, token_sep: str = "_"):
        super().__init__()
        
        self.board_code = board_code
        
        if is_null_or_empty(board_code):
            raise Exception("board_code is required")
        
        if tokens is not None and len(tokens) > 0:
            self.tokens = tokens
        elif not is_null_or_empty(token_sep):
            self.tokens = board_code.split(token_sep)
        else:
            self.tokens = [board_code]
        self.__names = []
        
    def add_name_sequence(self, indices: list[int | str]) -> bool:
        try:
            name = "_".join([(self.tokens[i] if isinstance(i, int) else i) for i in indices])
            self.__names.append(name)
            return True
        except IndexError as ex:
            error(f"index out of range: indices={indices}, tokens={self.tokens}")
        return False
        
    @property
    def names(self) -> list[str]:
        return self.__names

    @property
    def has_name(self) -> bool:
        return len(self.__names) > 0


def parse_board_code(board: str, port: str) -> BoardCode | None:
    result = run_cmd("parse_board_code", port=port, named_args=[("--board", board)], required=False)
    if result is not None:
        if isinstance(result, Result):
            return result.return_value
        elif isinstance(result, BoardCode):
            return result
        else:
            warn(f"parse_board_code returned unexpected type: {type(result)}")
            return result
    else:
        warn(f"parse_board_code did not return a BoardCode object: {result}")
        return None
    

@click.command(cls=GtrpalCommand, help="generates runtime config_generated.h file by merging together default, port, module, and user configs.")
@click.option("--board", required=True, help="full board code, underscore delimited")
@click.option("--port", required=True, help="port name that implements the board")
def parse_board_code_cmd(board: str, port: str) -> BoardCode | None:
    return parse_board_code(board, port)