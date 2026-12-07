"""Convert a Jupyter notebook (with stored outputs) to a Markdown file.

Used to generate the files ``examples/<name>.md`` of the Claude ``iode`` skill from the tutorial
notebooks ``doc/source/tutorial/<name>.ipynb`` (getting_started, pandas, numpy, larray).

- markdown cells are copied as they are,
- code cells are written in a ```python block,
- the text outputs of a code cell (stdout/stderr, ``text/plain`` results) follow in a ```text block
  introduced by ``Output:``. Long outputs are cut after ``--max-output-lines`` lines.
  Images and HTML outputs are replaced by their ``text/plain`` representation.

The notebook is NOT executed: the outputs stored in the notebook are used.
The output file is only rewritten if its content changes.

Usage::

    python notebook_to_markdown.py <notebook.ipynb> <output.md> [--max-output-lines N]
"""
import argparse
import json
from pathlib import Path

DEFAULT_MAX_OUTPUT_LINES = 20


def _text(value) -> str:
    return "".join(value) if isinstance(value, list) else value


def _output_text(output: dict) -> str:
    output_type = output.get("output_type")
    if output_type == "stream":
        return _text(output.get("text", ""))
    if output_type in ("execute_result", "display_data"):
        return _text(output.get("data", {}).get("text/plain", ""))
    if output_type == "error":
        return f"{output.get('ename', 'Error')}: {output.get('evalue', '')}"
    return ""


def _strip_lines(text: str) -> str:
    """Remove the trailing spaces of each line and the leading/trailing empty lines"""
    return "\n".join(line.rstrip() for line in text.split("\n")).strip("\n")


def _format_outputs(outputs: list, max_lines: int) -> str:
    text = "\n".join(out for out in (_output_text(output) for output in outputs) if out)
    text = _strip_lines(text)
    if not text.strip():
        return ""
    lines = text.split("\n")
    if max_lines > 0 and len(lines) > max_lines:
        nb_more = len(lines) - max_lines
        lines = lines[:max_lines] + [f"... ({nb_more} more lines)"]
    return "Output:\n```text\n" + "\n".join(lines) + "\n```"


def notebook_to_markdown(notebook_path: Path, max_output_lines: int = DEFAULT_MAX_OUTPUT_LINES) -> str:
    notebook = json.loads(notebook_path.read_text(encoding="utf-8"))
    blocks = []
    for cell in notebook["cells"]:
        source = _strip_lines(_text(cell.get("source", "")))
        cell_type = cell["cell_type"]
        if cell_type == "markdown":
            if source.strip():
                blocks.append(source)
        elif cell_type == "code":
            if not source.strip():
                continue
            blocks.append("```python\n" + source + "\n```")
            outputs = _format_outputs(cell.get("outputs", []), max_output_lines)
            if outputs:
                blocks.append(outputs)
        elif cell_type == "raw":
            if source.strip():
                blocks.append("```text\n" + source + "\n```")
    return "\n\n".join(blocks) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("notebook", type=Path, help="input Jupyter notebook (.ipynb)")
    parser.add_argument("output", type=Path, help="output Markdown file (.md)")
    parser.add_argument("--max-output-lines", type=int, default=DEFAULT_MAX_OUTPUT_LINES,
                        help=f"maximum number of lines of a cell output (default: {DEFAULT_MAX_OUTPUT_LINES}, "
                             f"0 = no limit)")
    args = parser.parse_args()

    markdown = notebook_to_markdown(args.notebook, args.max_output_lines)
    output: Path = args.output
    if output.exists() and output.read_text(encoding="utf-8") == markdown:
        print(f"{output} is up to date")
        return
    output.parent.mkdir(parents=True, exist_ok=True)
    # newline="\n": same file on Windows and Linux
    with open(output, "w", encoding="utf-8", newline="\n") as f:
        f.write(markdown)
    print(f"{output} written")


if __name__ == "__main__":
    main()
