import click
from tyos.rp2.__init__ import *
from tyos.board import BoardCode



@click.command(cls=GtrpalCommand, help="returns the current rp2 tokenized board code")
@click.option("--board", required=True, help="board code to tokenize")
@click.pass_context
def rp2_parse_board_code_cmd(context: click.Context, board: str):
    board_code = board
    if board_code.startswith("rp2"):
        board_code = board_code[3:]
    if not board_code.startswith("pico"):
        raise Exception("RP2 board codes must start with 'rp2pico': " + board_code)
    
    tokens = None
    
    if board_code == "picow":
        tokens = ["pico", "w"]
    elif board_code == "pico2":
        tokens = ["pico", "2"]
    elif board_code == "pico2w":
        tokens = ["pico", "2", "w"]
    else:
        tokens = ["pico"]
        
    board = BoardCode(board_code, tokens=tokens)
    board.add_name_sequence(range(0, len(tokens)))
    
    context.obj = board
    return board