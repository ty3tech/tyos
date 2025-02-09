from gtrpal.__init__ import *
from gtrpal.cmd import run_cmd
from gtrpal.cmd import GtrpalCommand




class BoardCode(dict):
    def __init__(self, board_code: str):
        super().__init__()
        self.board_code = board_code
        self.tokens = board_code.split("_")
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
    result = run_cmd("parse_board_code", port=port, ord_args=[board], required=False)
    if result and result.return_value and isinstance(result.return_value, BoardCode):
        return result.return_value
    else:
        error(f"parse_board_code did not return a BoardCode object: {result}")
        return None
    

@click.command(cls=GtrpalCommand, help="generates runtime config_generated.h file by merging together default, port, module, and user configs.")
@click.option("--board", required=True, help="full board code, underscore delimited")
@click.option("--port", required=True, help="port name that implements the board")
def parse_board_code_cmd(board: str, port: str) -> BoardCode | None:
    return parse_board_code(board, port)