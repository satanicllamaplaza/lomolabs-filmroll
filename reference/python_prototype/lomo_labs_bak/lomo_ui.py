from rich.console import Console
from rich.layout import Layout
from rich.panel import Panel
from rich.text import Text
from rich.prompt import Prompt

console_state = "welcome"

console = Console()
layout = Layout()

welcome_text = "HELLO"

layout.split_column(
    Layout(name="data center"),
    Layout(name="process log")
)

layout["data center"].split_row(
    Layout(name="file tree"),
    Layout(name="user interface"),
    Layout(name="menu")
)

layout["menu"].split_column(
    Layout(name="black and white"),
    Layout(name="expired film"),
    Layout(name="flip the brownie"),
    Layout(name="film soup")
)

layout["process log"].size = 10

if console_state == "welcome":

    program_name = Panel(
        welcome_text,
        title="Welcome to Lomo Labs",  # Title stays at the top
        subtitle="by satanicllamaplaza",  # Subtitle stays at the bottom
        style="bold blue",  # Apply styling to the content
        expand=True
    )

    layout["user interface"].update(program_name)

    console.print(layout)


    path_to_tilm = Prompt.ask("which roll of film would you like to develop?")



console.print(layout)
