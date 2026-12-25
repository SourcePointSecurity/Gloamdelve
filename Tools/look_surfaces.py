"""Draws the surface materials without Unreal, straight from the graph and the HLSL in ue_surfaces.py. Any Python with numpy.

  python look_surfaces.py --check                              builds the graphs, runs every instance, names what is wrong
  python look_surfaces.py --out FILE.png MI_Slate_F MI_Kelp_F  one strip for each, seen as in the game: 15 m away, from above
      [--on 0] [--level 0|1|2] [--near] [--touch] [--textures DIR]

This is a judge of wiring, spelling and colour, not of the final light: one lamp, a dim sky, no shadows, no Lumen.
It knows only the part of HLSL that ue_surfaces.py uses, and is stricter than the real compiler: vectors never change size by themselves.
"""
import argparse
import os
import re
import struct
import sys
import types
import zlib

import numpy as np

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
F = np.float32


# ---------------------------------------------------------------- HLSL

WORD = re.compile(r"\s*(?://[^\n]*\n\s*)*(?:(\d+\.\d*(?:[eE][-+]?\d+)?|\.\d+|\d+)|([A-Za-z_]\w*)|(<=|>=|==|!=|&&|\|\||\+=|-=|\*=|/=|\+\+|[-+*/<>=!?:;,.(){}\[\]]))")
TYPES = {"float": 1, "float2": 2, "float3": 3, "float4": 4, "int": 1, "bool": 1}
LEVELS = (("||",), ("&&",), ("==", "!="), ("<", ">", "<=", ">="), ("+", "-"), ("*", "/"))


class Trouble(Exception):
    pass


def words(text):
    text, at, out = re.sub(r"//[^\n]*", "", text) + "\n", 0, []
    while text[at:].strip():
        hit = WORD.match(text, at)
        if not hit:
            raise Trouble("cannot read: " + text[at:at + 40].strip())
        out.append(hit.group(1) and ("num", float(hit.group(1))) or hit.group(2) and ("name", hit.group(2)) or ("sign", hit.group(3)))
        at = hit.end()
    return out + [("end", "")]


class Parser:
    def __init__(self, text):
        self.w, self.i = words(text), 0

    def peek(self, value=None, ahead=0):
        kind, got = self.w[min(self.i + ahead, len(self.w) - 1)]
        return got if value is None else (kind != "num" and got == value)

    def take(self, value=None):
        kind, got = self.w[self.i]
        if value is not None and (kind == "num" or got != value):
            raise Trouble("wanted %s, found %s after %s" % (value, got, " ".join(str(x[1]) for x in self.w[max(0, self.i - 12):self.i])))
        self.i += 1
        return got

    def block(self):
        if self.peek("{"):
            self.take()
            out = []
            while not self.peek("}"):
                out.append(self.statement())
            self.take()
            return ("block", out)
        return self.statement()

    def program(self):
        out = []
        while self.w[self.i][0] != "end":
            out.append(self.statement())
        return ("block", out)

    def statement(self):
        if self.peek("["):
            self.take(), self.take(), self.take("]")
            return self.statement()
        if self.peek("{"):
            return self.block()
        if self.peek("if"):
            self.take(), self.take("(")
            test = self.whole()
            self.take(")")
            yes, no = self.block(), None
            if self.peek("else"):
                self.take()
                no = self.block()
            return ("if", test, yes, no)
        if self.peek("for"):
            self.take(), self.take("(")
            start = self.statement()
            test = self.whole()
            self.take(";")
            name = self.take()
            self.take("++"), self.take(")")
            return ("for", start, test, name, self.block())
        if self.peek("return"):
            self.take()
            value = self.whole()
            self.take(";")
            return ("return", value)
        if self.peek() in TYPES and self.w[self.i + 1][0] == "name":
            size, out = TYPES[self.take()], []
            while True:
                name, count = self.take(), 0
                if self.peek("["):
                    self.take()
                    count = int(self.take())
                    self.take("]")
                self.take("=")
                if count:
                    self.take("{")
                    items = [self.whole()]
                    while self.peek(","):
                        self.take()
                        items.append(self.whole())
                    self.take("}")
                    if len(items) != count:
                        raise Trouble("%s wants %d entries and has %d" % (name, count, len(items)))
                    out.append(("list", name, size, items))
                else:
                    out.append(("new", name, size, self.whole()))
                if not self.peek(","):
                    break
                self.take()
            self.take(";")
            return ("many", out)
        target = self.after()
        sign = self.take()
        if sign not in ("=", "+=", "-=", "*=", "/="):
            raise Trouble("a statement that does nothing near " + str(target))
        value = self.whole()
        self.take(";")
        return ("set", target, sign, value)

    def whole(self):
        test = self.level(0)
        if not self.peek("?"):
            return test
        self.take()
        yes = self.whole()
        self.take(":")
        return ("pick", test, yes, self.whole())

    def level(self, n):
        if n == len(LEVELS):
            return self.sign()
        left = self.level(n + 1)
        while self.w[self.i][0] == "sign" and self.peek() in LEVELS[n]:
            sign = self.take()
            left = ("two", sign, left, self.level(n + 1))
        return left

    def sign(self):
        if self.w[self.i][0] == "sign" and self.peek() in ("-", "!"):
            return ("one", self.take(), self.sign())
        return self.after()

    def after(self):
        kind, got = self.w[self.i]
        self.i += 1
        if kind == "num":
            out = ("num", got)
        elif kind == "name":
            out = ("call", got, self.inputs()) if self.peek("(") else ("name", got)
        elif got == "(":
            out = self.whole()
            self.take(")")
        else:
            raise Trouble("did not expect %s after %s" % (got, " ".join(str(x[1]) for x in self.w[max(0, self.i - 12):self.i])))
        while self.w[self.i][0] == "sign" and self.peek() in (".", "["):
            if self.take() == "[":
                out = ("at", out, self.whole())
                self.take("]")
            else:
                name = self.take()
                out = ("tell", out, name, self.inputs()) if self.peek("(") else ("part", out, name)
        return out

    def inputs(self):
        self.take("(")
        out = []
        while not self.peek(")"):
            out.append(self.whole())
            if self.peek(","):
                self.take()
        self.take(")")
        return out


def same(name, *values):
    """All vectors of one length, single numbers spread over them."""
    size = max(v.shape[1] for v in values)
    if any(v.shape[1] not in (1, size) for v in values):
        raise Trouble("%s mixes sizes %s" % (name, [v.shape[1] for v in values]))
    return values


def clip01(x):
    return np.clip(x, 0, 1)


def smooth(a, b, x):
    t = clip01((x - a) / np.where(b - a == 0, 1e-9, b - a))
    return t * t * (3 - 2 * t)


CALLS = {
    "abs": (1, np.abs), "sin": (1, np.sin), "cos": (1, np.cos), "floor": (1, np.floor), "frac": (1, lambda x: x - np.floor(x)),
    "sqrt": (1, lambda x: np.sqrt(np.maximum(x, 0))), "saturate": (1, clip01), "log2": (1, lambda x: np.log2(np.maximum(x, 1e-20))),
    "max": (2, np.maximum), "min": (2, np.minimum), "step": (2, lambda a, x: (x >= a).astype(F)), "pow": (2, lambda a, b: np.maximum(a, 0) ** b),
    "lerp": (3, lambda a, b, t: a + (b - a) * t), "clamp": (3, lambda x, a, b: np.minimum(np.maximum(x, a), b)), "smoothstep": (3, smooth)}


class Runner:
    """Runs one piece of code for all pixels at once. Both sides of a branch are worked out, and a mask decides what stays."""

    def __init__(self, tree, count, inputs, outputs, title):
        self.n, self.title, self.outputs = count, title, outputs
        self.scopes = [dict(inputs), {name: np.zeros((count, size), F) for name, size in outputs}]
        self.result, self.gone = None, np.zeros((count, 1), bool)
        self.tree, self.reads, self.used = tree, 0.0, set()

    def run(self):
        self.do(self.tree, np.ones((self.n, 1), bool))
        if self.result is None or not self.gone.all():
            raise Trouble("some pixels never reach a return")
        return self.result, self.scopes[1]

    def find(self, name):
        for scope in reversed(self.scopes):
            if name in scope:
                self.used.add(name)
                return scope
        raise Trouble("unknown name " + name)

    def do(self, tree, mask):
        kind = tree[0]
        if kind == "block":
            self.scopes.append({})
            for part in tree[1]:
                self.do(part, mask & ~self.gone)
            self.scopes.pop()
        elif kind == "many":
            for part in tree[1]:
                self.do(part, mask)
        elif kind == "new":
            value = self.fit(self.value(tree[3], mask), tree[2], tree[1])
            if tree[1] in self.scopes[-1] or (len(self.scopes) == 3 and (tree[1] in self.scopes[0] or tree[1] in self.scopes[1])):
                raise Trouble(tree[1] + " is declared twice")
            self.scopes[-1][tree[1]] = np.array(value, F)
        elif kind == "list":
            self.scopes[-1][tree[1]] = [self.fit(self.value(v, mask), tree[2], tree[1]) for v in tree[3]]
        elif kind == "if":
            test = self.single(self.value(tree[1], mask), "if") > 0.5
            if (mask & test).any():
                self.do(tree[2], mask & test)
            if tree[3] and (mask & ~test).any():
                self.do(tree[3], mask & ~test)
        elif kind == "for":
            self.scopes.append({})
            self.do(tree[1], mask)
            while (self.value(tree[2], mask) > 0.5).all():
                self.do(tree[4], mask)
                self.find(tree[3])[tree[3]] = self.find(tree[3])[tree[3]] + 1
            self.scopes.pop()
        elif kind == "return":
            value = self.value(tree[1], mask)
            self.result = np.zeros((self.n, value.shape[1]), F) if self.result is None else self.result
            now = mask & ~self.gone
            self.result = np.where(now, self.fit(value, self.result.shape[1], "return"), self.result)
            self.gone = self.gone | now
        else:
            self.assign(tree, mask)

    def assign(self, tree, mask):
        _, target, sign, value = tree
        swizzle = None
        if target[0] == "part":
            target, swizzle = target[1], target[2]
        if target[0] != "name":
            raise Trouble("cannot write to " + str(target))
        scope = self.find(target[1])
        if scope is self.scopes[0]:
            raise Trouble("writes to its input " + target[1])
        old = scope[target[1]]
        places = list(range(old.shape[1])) if swizzle is None else self.places(swizzle, old.shape[1])
        new = self.value(value, mask)
        if sign != "=":
            new = self.two(sign[0], old[:, places], new)
        new = self.fit(new, len(places), target[1])
        out = old.copy()
        out[:, places] = np.where(mask & ~self.gone, new, old[:, places])
        scope[target[1]] = out

    @staticmethod
    def places(swizzle, size):
        letters = "xyzw" if swizzle[0] in "xyzw" else "rgba"
        if any(c not in letters[:size] for c in swizzle):
            raise Trouble("no .%s in a vector of %d" % (swizzle, size))
        return [letters.index(c) for c in swizzle]

    @staticmethod
    def fit(value, size, name):
        if value.shape[1] not in (1, size):
            raise Trouble("%s has %d numbers and is given %d" % (name, size, value.shape[1]))
        return np.broadcast_to(value, (value.shape[0], size))

    @staticmethod
    def single(value, name):
        if value.shape[1] != 1:
            raise Trouble(name + " wants one number, not a vector")
        return value

    @staticmethod
    def two(sign, a, b):
        same(sign, a, b)
        if sign in ("&&", "||"):
            Runner.single(a, sign), Runner.single(b, sign)
        return {"+": lambda: a + b, "-": lambda: a - b, "*": lambda: a * b, "/": lambda: a / np.where(b == 0, 1e-20, b), "<": lambda: a < b,
                ">": lambda: a > b, "<=": lambda: a <= b, ">=": lambda: a >= b, "==": lambda: a == b, "!=": lambda: a != b,
                "&&": lambda: (a > 0.5) & (b > 0.5), "||": lambda: (a > 0.5) | (b > 0.5)}[sign]().astype(F)

    def value(self, tree, mask):
        kind = tree[0]
        if kind == "num":
            return np.full((self.n, 1), tree[1], F)
        if kind == "name":
            found = self.find(tree[1])[tree[1]]
            if not isinstance(found, np.ndarray):
                raise Trouble(tree[1] + " is no number")
            return found
        if kind == "one":
            inner = self.value(tree[2], mask)
            return -inner if tree[1] == "-" else (inner < 0.5).astype(F)
        if kind == "two":
            return self.two(tree[1], self.value(tree[2], mask), self.value(tree[3], mask))
        if kind == "pick":
            test, yes, no = (self.value(t, mask) for t in tree[1:])
            same("?:", yes, no)
            return np.where(self.single(test, "?") > 0.5, yes, no)
        if kind == "at":
            index = self.value(tree[2], mask)
            return self.find(tree[1][1])[tree[1][1]][int(index[0, 0])]
        if kind == "part":
            if tree[1] == ("name", "View"):
                if tree[2] != "MaterialTextureDerivativeMultiply":
                    raise Trouble("unknown View." + tree[2])
                return np.ones((self.n, 1), F)
            inner = self.value(tree[1], mask)
            return inner[:, self.places(tree[2], inner.shape[1])]
        if kind == "tell":
            if tree[2] != "SampleGrad" or tree[3][0] != ("part", ("name", "View"), "MaterialTextureBilinearWrapedSampler"):
                raise Trouble("unknown call ." + tree[2])
            uv, gx, gy = (self.fit(self.value(t, mask), 2, "SampleGrad") for t in tree[3][1:])
            live = mask & ~self.gone
            self.reads += float(live.mean())
            return look_up(self.find(tree[1][1])[tree[1][1]], uv, gx, gy, live[:, 0])
        name, given = tree[1], [self.value(t, mask) for t in tree[2]]
        if name in TYPES:
            size = TYPES[name]
            if len(given) == 1 and given[0].shape[1] == 1:
                return self.fit(given[0], size, name)
            if sum(g.shape[1] for g in given) != size:
                raise Trouble("%s is given %d numbers" % (name, sum(g.shape[1] for g in given)))
            return np.concatenate(given, 1)
        if name == "dot":
            same(name, *given)
            return (given[0] * given[1]).sum(1, keepdims=True)
        if name == "length":
            return np.sqrt((given[0] ** 2).sum(1, keepdims=True))
        if name == "normalize":
            return given[0] / np.maximum(np.sqrt((given[0] ** 2).sum(1, keepdims=True)), 1e-12)
        if name not in CALLS or CALLS[name][0] != len(given):
            raise Trouble("unknown call %s with %d inputs" % (name, len(given)))
        return CALLS[name][1](*same(name, *given)).astype(F)


# ---------------------------------------------------------------- Textures

def read_png(path):
    """8 bit, 3 or 4 channels, filters none and up: what kit_textures.py writes."""
    with open(path, "rb") as handle:
        data = handle.read()
    at, body, head = 8, b"", None
    while at < len(data):
        size, kind = struct.unpack(">I4s", data[at:at + 8])
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", data[at + 8:at + 8 + size])
        elif kind == b"IDAT":
            body += data[at + 8:at + 8 + size]
        at += size + 12
    channels = {2: 3, 6: 4}[head[3]]
    rows = np.frombuffer(zlib.decompress(body), np.uint8).reshape(head[1], head[0] * channels + 1)
    if rows[0, 0] not in (0, 2) or (rows[1:, 0] != 2).any():
        raise Trouble("not written by kit_textures.py: " + path)
    return np.cumsum(rows[:, 1:], 0, dtype=np.uint8).reshape(head[1], head[0], channels)


class Picture:
    def __init__(self, path):
        image = read_png(path).astype(F) / 255
        if path.endswith("_C.png"):
            image = np.where(image <= .04045, image / 12.92, ((image + .055) / 1.055) ** 2.4).astype(F)
        if image.shape[2] == 3:
            image = np.concatenate([image, np.ones_like(image[..., :1])], 2)
        self.levels = [image]
        while self.levels[-1].shape[0] > 1:
            a = self.levels[-1]
            self.levels.append(a.reshape(a.shape[0] // 2, 2, a.shape[1] // 2, 2, 4).mean((1, 3)))


def look_up(picture, uv, gx, gy, live):
    out = np.zeros((uv.shape[0], 4), F)
    where = np.nonzero(live)[0]
    if not len(where):
        return out
    uv, gx, gy = uv[where], gx[where], gy[where]
    full = picture.levels[0].shape[0]
    a, b = np.sqrt((gx ** 2).sum(1)), np.sqrt((gy ** 2).sum(1))
    level = np.clip(np.log2(np.maximum(np.sqrt(np.maximum(a * b, 1e-16)), np.maximum(a, b) / 4) * full + 1e-9), 0, len(picture.levels) - 1)
    low, part = np.floor(level).astype(int), (level - np.floor(level))[:, None]

    def tap(which):
        got = np.zeros((len(where), 4), F)
        for n in np.unique(which):
            mine = np.nonzero(which == n)[0]
            image = picture.levels[n]
            size = image.shape[0]
            x, y = uv[mine, 0] * size - .5, uv[mine, 1] * size - .5
            ix, iy = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64)
            fx, fy = (x - ix)[:, None], (y - iy)[:, None]
            x0, x1, y0, y1 = ix % size, (ix + 1) % size, iy % size, (iy + 1) % size
            got[mine] = (image[y0, x0] * (1 - fx) + image[y0, x1] * fx) * (1 - fy) + (image[y1, x0] * (1 - fx) + image[y1, x1] * fx) * fy
        return got
    out[where] = tap(low) * (1 - part) + tap(np.minimum(low + 1, len(picture.levels) - 1)) * part
    return out


# ---------------------------------------------------------------- A stand-in for the engine's Python, just enough to build the graphs

class Box:
    """An object with properties, as unreal.CustomInput and the like."""

    def __init__(self, **values):
        self.values = values

    def set_editor_property(self, name, value):
        self.values[name] = value

    def get_editor_property(self, name):
        return self.values[name]


class Node(Box):
    def __init__(self, kind):
        super().__init__()
        self.kind, self.links = kind, {}


class Words(type):
    """An enum that has every name and gives it back."""

    def __getattr__(cls, name):
        if name.startswith("__"):
            raise AttributeError(name)
        return name


PINS = {"Multiply": "A B", "Add": "A B", "Max": "A B", "DotProduct": "A B", "AppendVector": "A B", "If": "A B AGreaterThanB AEqualsB ALessThanB",
        "StaticSwitchParameter": "True False Value", "ComponentMask": "Input", "Transform": "Input", "TruncateLWC": "Input", "Saturate": "Input",
        "DDX": "Value", "DDY": "Value", "TextureSample": "UVs MipLevel", "ShadowReplace": "Default Shadow", "Panner": "Coordinate Time Speed",
        "LinearInterpolate": "A B Alpha", "DepthFade": "Opacity FadeDistance", "OneMinus": "Input", "Fresnel": "ExponentIn BaseReflectFractionIn Normal"}
OUTS = {"VertexColor": "RGB R G B A", "VectorParameter": "RGB R G B A", "TextureSample": "RGB R G B A RGBA"}


def stand_in(textures):
    un = types.ModuleType("unreal")
    un.outs = {}

    class Library:
        @staticmethod
        def create_material_expression(material, kind, x, y):
            return Node(kind)

        @staticmethod
        def connect_material_expressions(node, out, target, pin):
            pins = [i.values["InputName"] for i in target.values["Inputs"]] if target.kind == "Custom" else PINS.get(target.kind, "").split()
            outs = [o.values["OutputName"] for o in node.values["AdditionalOutputs"]] + ["return"] if node.kind == "Custom" else OUTS.get(node.kind, "").split()
            if (pin and pin not in pins) or not pins or (out and out not in outs):
                return False
            target.links[pin or pins[0]] = (node, out)
            return True

        @staticmethod
        def connect_material_property(node, name, what):
            un.outs[what] = (node, name)
            return True

        @staticmethod
        def get_material_expression_input_names(node):
            return PINS.get(node.kind, "").split()
    un.MaterialEditingLibrary = Library
    un.LinearColor = lambda *v: tuple(v)
    un.CustomInput = un.CustomOutput = Box
    un.Paths = types.SimpleNamespace(project_dir=lambda: PROJECT, convert_relative_path_to_full=lambda x: x)
    un.EditorAssetSubsystem = None
    un.get_editor_subsystem = lambda _: types.SimpleNamespace(load_asset=lambda path: path.split("/")[-1])

    def missing(name):
        if name.startswith("MaterialExpression"):
            return name[len("MaterialExpression"):]
        return Words(name, (), {})
    un.__getattr__ = missing
    return un


class Material:
    @staticmethod
    def get_name():
        return "material"


# ---------------------------------------------------------------- Running a graph

TREES = {}


class World:
    """What the graph can ask of the engine: a floor or a wall, one row for each pixel."""

    def __init__(self, surfaces, textures, at, dx, dy, normal, view, paint, rand, settings):
        self.s, self.textures = surfaces, textures
        self.at, self.dx, self.dy, self.normal, self.view, self.paint, self.rand = at, dx, dy, normal, view, paint, rand
        self.settings, self.pictures, self.n = settings, {}, len(at)

    def picture(self, name):
        if name not in self.pictures:
            path = next((p for p in (os.path.join(d, name + ".png") for d in self.textures) if os.path.isfile(p)), None)
            if not path:
                raise Trouble("no file for " + name)
            self.pictures[name] = Picture(path)
        return self.pictures[name]

    def instance(self, name):
        _, self.vectors, self.scalars, self.switches = self.s.numbers_for(name)
        self.slot, self.done, self.reads, self.models = name.split("_")[1], {}, 0.0, set()

    def flat(self, *numbers):
        return np.broadcast_to(np.array(numbers, F), (self.n, len(numbers)))

    def get(self, link):
        """The value behind a link, with how it changes to the right and downwards."""
        node, out = link
        if id(node) not in self.done:
            self.done[id(node)] = self.work(node)
        got = self.done[id(node)]
        if node.kind == "Custom":
            return got[out or "return"]
        if out and out != "RGBA" and node.kind in OUTS:
            places = {"RGB": [0, 1, 2], "R": [0], "G": [1], "B": [2], "A": [3]}[out]
            return tuple(v[:, places] for v in got)
        if node.kind == "VertexColor" or (node.kind in ("VectorParameter", "TextureSample") and out != "RGBA"):
            return tuple(v[:, :3] for v in got)
        return got

    def work(self, node):
        kind, val = node.kind, node.values
        still = lambda v: (np.asarray(v, F), np.zeros_like(v, F), np.zeros_like(v, F))
        links = node.links
        if kind == "StaticSwitchParameter":
            return self.get(links["True" if self.switches.get(val["ParameterName"], val["DefaultValue"]) else "False"])
        if kind == "ShadingModel":
            self.models.add(val["ShadingModel"])
            return still(self.flat({"MSM_DefaultLit": 0, "MSM_ClearCoat": 1, "MSM_Subsurface": 2, "MSM_Cloth": 3}[val["ShadingModel"]]))
        if kind == "ScalarParameter":
            if val["ParameterName"] not in self.scalars and val["ParameterName"] not in ("Fade",):
                raise Trouble("no instance gives " + val["ParameterName"])
            return still(self.flat(self.scalars.get(val["ParameterName"], val["DefaultValue"])))
        if kind == "VectorParameter":
            return still(self.flat(*self.vectors[val["ParameterName"]]))
        if kind == "CollectionParameter":
            got = self.settings.get(val["ParameterName"], (0, 0, 0, 0) if val["ParameterName"][:2] in ("At", "Do") else 0)
            return still(self.flat(*got) if isinstance(got, tuple) else self.flat(got))
        if kind == "TextureObjectParameter":
            return self.picture({"ColourMap": "T_%s_C", "PackedMap": "T_%s_R", "SlopeMap": "T_%s_N"}[val["ParameterName"]] % self.slot
                                if val["ParameterName"] in ("ColourMap", "PackedMap", "SlopeMap") else val["Texture"])
        simple = {"PerInstanceRandom": lambda: still(self.rand), "Constant": lambda: still(self.flat(val["R"])), "Time": lambda: still(self.flat(3.0)),
                  "Constant3Vector": lambda: still(self.flat(*val["Constant"][:3])), "Constant4Vector": lambda: still(self.flat(*val["Constant"])),
                  "WorldPosition": lambda: (self.at, self.dx, self.dy), "LocalPosition": lambda: (self.at, self.dx, self.dy),
                  "VertexNormalWS": lambda: still(self.normal), "VertexColor": lambda: still(self.paint), "CameraVectorWS": lambda: still(self.view),
                  "PixelDepth": lambda: still(self.flat(1500.0)), "TextureCoordinate": lambda: tuple(v[:, :2] / 100 for v in (self.at, self.dx, self.dy)),
                  "Fresnel": lambda: still(np.maximum(1 - np.abs((self.normal * self.view).sum(1, keepdims=True)), 0) ** val["Exponent"])}
        if kind in simple:
            return simple[kind]()
        got = {pin: self.get(link) for pin, link in links.items()}
        if kind in ("Multiply", "Add"):
            a, b = got["A"], got.get("B") or still(self.flat(val.get("ConstB", 1.0)))
            same(kind, a[0], b[0])
            if kind == "Add":
                return tuple(x + y for x, y in zip(a, b))
            return a[0] * b[0], a[1] * b[0] + a[0] * b[1], a[2] * b[0] + a[0] * b[2]
        if kind == "Max":
            return still(np.maximum(got["A"][0], got["B"][0]))
        if kind == "DotProduct":
            same(kind, got["A"][0], got["B"][0])
            return tuple((x * got["B"][0]).sum(1, keepdims=True) for x in got["A"])
        if kind == "AppendVector":
            return tuple(np.concatenate([x, y], 1) for x, y in zip(got["A"], got["B"]))
        if kind == "If":
            return still(np.where(got["A"][0] >= val["ConstB"], got["AGreaterThanB"][0], got["ALessThanB"][0]))
        inner = next(iter(got.values()), None)
        if kind == "ComponentMask":
            places = [i for i, c in enumerate("RGBA") if val[c]]
            if max(places) >= inner[0].shape[1]:
                raise Trouble("a mask wants more than there is")
            return tuple(v[:, places] for v in inner)
        if kind in ("TruncateLWC",):
            return inner
        if kind == "Transform":                               # the piece stands unturned; its mesh UVs run along X and Y
            return inner
        if kind in ("DDX", "DDY"):
            return still(inner[1 if kind == "DDX" else 2])
        if kind == "Panner":
            return tuple(v + 3.0 * np.array([val["SpeedX"], val["SpeedY"]], F) if n == 0 else v for n, v in enumerate(inner))
        if kind == "DepthFade":                               # something stands in the water wherever X is near a whole 200 cm
            near = np.clip(np.abs((self.at[:, :1] / 200) % 1 - .5) * 200 / val["FadeDistanceDefault"], 0, 1)
            return still(got["Opacity"][0] * near)
        if kind == "TextureSample":
            uv = got["UVs"]
            self.reads += 1
            grads = (uv[1], uv[2]) if "MipLevel" not in got else (np.zeros_like(uv[0]) + 2.0 ** got["MipLevel"][0] / 1024, np.zeros_like(uv[0]))
            return still(look_up(self.picture(val["Texture"]), uv[0], *grads, np.ones(self.n, bool)))
        if kind == "Custom":
            if val["Code"] not in TREES:
                TREES[val["Code"]] = Parser(val["Code"]).program()
            outs = [(o.values["OutputName"], int(o.values["OutputType"][-1])) for o in val["AdditionalOutputs"]]
            run = Runner(TREES[val["Code"]], self.n, {k: v[0] if isinstance(v, tuple) else v for k, v in got.items()}, outs, val["Description"])
            try:
                result, more = run.run()
            except Trouble as error:
                raise Trouble("%s: %s" % (val["Description"], error))
            if result.shape[1] != int(val["OutputType"][-1]):
                raise Trouble("%s returns %d numbers" % (val["Description"], result.shape[1]))
            self.reads += run.reads
            unused = set(got) - run.used
            if unused:
                self.idle.setdefault(val["Description"], set(unused)).intersection_update(unused)
            else:
                self.idle[val["Description"]] = set()
            everything = dict(more, **{"return": result})
            if not all(np.isfinite(v).all() for v in everything.values()):
                raise Trouble("%s makes numbers that are not finite: %s" % (val["Description"], [k for k, v in everything.items() if not np.isfinite(v).all()]))
            return {k: still(v) for k, v in everything.items()}
        raise Trouble("this program does not know the node " + kind)

    idle = {}


# ---------------------------------------------------------------- A floor of slabs under a lamp

def scene(width, height, near, lens=0.466):
    """Rows of slabs with joints, and a wall behind them. The camera of the game: 15 m away, 55 degrees down."""
    away, pitch = 1500.0 if not near else 420.0, np.radians(55)      # lens: half of 50 degrees
    ahead = np.array([0, np.cos(pitch), -np.sin(pitch)])
    side, up = np.array([1.0, 0, 0]), np.array([0, np.sin(pitch), np.cos(pitch)])
    eye = -ahead * away + np.array([900.0, 700.0, 0])
    v, u = np.mgrid[0:height, 0:width].astype(np.float64)

    def hit(u, v):
        ray = ahead + ((u + .5) / width * 2 - 1)[..., None] * lens * side + (1 - (v + .5) / height * 2)[..., None] * lens * height / width * up
        ray /= np.linalg.norm(ray, axis=-1, keepdims=True)
        floor = -eye[2] / ray[..., 2]
        wall = (980 if not near else 800) - eye[1]
        wall = wall / np.maximum(ray[..., 1], 1e-6)
        wall = np.where(eye[2] + wall * ray[..., 2] > 0, wall, 1e9)
        return eye + ray * np.minimum(floor, wall)[..., None], wall < floor, ray
    at, wall, ray = hit(u, v)
    dx, dy = hit(u + 1, v)[0] - at, hit(u, v + 1)[0] - at
    dx, dy = np.where(np.abs(dx) > 60, 0, dx), np.where(np.abs(dy) > 60, 0, dy)
    normal = np.where(wall[..., None], [0, -1.0, 0], [0, 0, 1.0])
    a, b = at[..., 0], np.where(wall, at[..., 2], at[..., 1])
    row = np.floor(b / 100)
    long = 100 + 60 * ((row * 7) % 3)
    shift = (row % 2) * 70 + row * 13
    col = np.floor((a + shift) / long)
    fx, fy = (a + shift) - col * long, b - row * 100
    edge = np.minimum(np.minimum(fx, long - fx), np.minimum(fy, 100 - fy))
    ease = lambda lo, hi, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - lo) / (hi - lo), 0, 1))
    shade = .30 + .70 * ease(.8, 5, edge)
    worn = (1 - ease(2, 9, edge)) * ease(.8, 2.5, edge) * .8
    grown = (1 - ease(1, 16, edge)) * .55
    part = np.floor(((np.sin(row * 12.9 + col * 78.2) * 43758.5) % 1) * 240 + 8) / 255
    part = np.where(np.sin(row * 3.3 + col * 5.1) > .75, 0, part)
    paint = np.stack([shade, shade * (1 - worn), shade * (1 - grown), part], -1)
    rand = (np.sin(np.floor(at[..., 0] / 400) * 12.3 + np.floor(at[..., 1] / 400) * 45.1) * 437.5) % 1
    line = lambda x, k: x.reshape(-1, k).astype(F)
    return dict(at=line(at, 3), dx=line(dx, 3), dy=line(dy, 3), normal=line(normal, 3), view=line(-ray, 3), paint=line(paint, 4), rand=line(rand, 1)), eye


def light(world, outs, near):
    get = lambda name: world.get(outs[name])[0]
    colour, rough, metal, nrm = get("MP_BaseColor"), get("MP_Roughness"), get("MP_Metallic"), get("MP_Normal")
    model, coat, coat_rough = get("MP_ShadingModel"), get("MP_CustomData0"), get("MP_CustomData1")
    through, solid, glow, open_, spec = get("MP_SubsurfaceColor"), get("MP_Opacity"), get("MP_EmissiveColor"), get("MP_AmbientOcclusion"), get("MP_Specular")
    v = world.view
    f0 = .08 * spec * (1 - metal) + colour * metal
    out = glow + colour * (1 - metal) * open_ * np.array([.20, .25, .34]) * (.6 + .4 * nrm[:, 2:3])

    def lobe(r, f, h, n, l):
        a2 = np.maximum(r, .05) ** 4
        nh, nl, nv = (np.clip((x).sum(1, keepdims=True), 1e-3, 1) for x in (n * h, n * l, n * v))
        d = a2 / (np.pi * (nh * nh * (a2 - 1) + 1) ** 2)
        k = np.maximum(r, .05) ** 2 / 2
        return f * d / (4 * (nl * (1 - k) + k) * (nv * (1 - k) + k))
    mid = np.array([900.0, 700.0, 0]) if not near else np.array([900.0, 640.0, 0])
    for place, tone, power in ((mid + [-420, 180, 190], (1.0, .62, .30), 150000), (mid + [430, -30, 260], (.50, .72, 1.0), 120000), (mid + [60, 330, 150], (1.0, .75, .5), 60000)):
        to = place - world.at
        dist2 = (to * to).sum(1, keepdims=True)
        l = to / np.sqrt(dist2)
        nl = np.clip((nrm * l).sum(1, keepdims=True), 0, 1)
        h = (l + v) / np.linalg.norm(l + v, axis=1, keepdims=True)
        ray = np.array(tone) * power / (dist2 + 2500)
        diffuse = colour * (1 - metal) / np.pi
        base = (diffuse + lobe(rough, f0, h, nrm, l)) * nl
        top = coat * lobe(coat_rough, .04, h, nrm, l) * nl
        soft = through * (1 - solid) * (.35 + .65 * np.clip((nrm * l).sum(1, keepdims=True) * .5 + .5, 0, 1)) / np.pi
        nap = through * coat * (1 - np.clip((nrm * v).sum(1, keepdims=True), 0, 1)) ** 2 * nl / np.pi
        out = out + ray * (base + np.where(model == 1, top, 0) + np.where(model == 2, soft * .8, 0) + np.where(model == 3, nap, 0))
    # A dim room to mirror: warm above, dark below.
    r = 2 * (nrm * v).sum(1, keepdims=True) * nrm - v
    room = np.array([.16, .20, .27]) * np.clip(r[:, 2:3] * .5 + .5, 0, 1) ** 2 + np.array([.5, .30, .14]) * np.exp(-((r[:, 0:1] + .35) / .22) ** 2) * np.clip(r[:, 2:3], 0, 1)
    edge = (1 - np.clip((nrm * v).sum(1, keepdims=True), 0, 1)) ** 5
    out = out + room * (f0 + (1 - f0) * edge * (1 - rough)) * (1 - rough) ** 2 * 2 * open_
    out = out + np.where(model == 1, coat * room * (.04 + .96 * edge) * (1 - coat_rough) ** 2 * 2, 0)
    out = out / (1 + out * .45)
    out = np.clip(out, 0, 1)
    return np.where(out <= .0031308, out * 12.92, 1.055 * out ** (1 / 2.4) - .055)


TOUCHES = {"Count": 3.0, "At0": (560, 640, 0, 170), "Do0": (1.0, 0, 0, 0), "At1": (900, 640, 0, 170), "Do1": (0, 1.0, 0, .8),
           "At2": (1240, 640, 0, 170), "Do2": (0, 0, 1.0, 0)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("names", nargs="*")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--out", default="")
    ap.add_argument("--on", type=float, default=1)
    ap.add_argument("--level", type=float, default=1)
    ap.add_argument("--near", action="store_true")
    ap.add_argument("--touch", action="store_true")
    ap.add_argument("--textures", action="append", default=[])
    ap.add_argument("--size", default="1200x420")
    args = ap.parse_args()
    folders = args.textures + [os.path.join(PROJECT, "Art", "Textures")]
    sys.modules["unreal"] = stand_in(folders)
    sys.path.insert(0, HERE)
    import ue_surfaces as surfaces
    surfaces.pick = lambda _, name: name                      # the stand-in's enums have every name, so there is nothing to look for
    facts = next(p for p in (os.path.join(d, "sizes.json") for d in reversed(folders)) if os.path.isfile(p))
    surfaces.TEXTURE_FILES = os.path.dirname(facts)
    every = {}
    for master, fill in ((surfaces.GLOW, surfaces.fill_glow), (surfaces.VEIL, surfaces.fill_veil), (surfaces.WATER, surfaces.fill_water), (surfaces.LIT, surfaces.fill_lit)):
        graph = surfaces.Graph(Material)
        fill(graph)
        outs = dict(surfaces.unreal.outs)
        every[master] = outs
        surfaces.unreal.outs.clear()
        print("graph %s: %d nodes, %s" % (master, graph.count, ", ".join(sorted(outs))))
    outs.pop("MP_OpacityMask", None)                          # the thinning pattern reads the screen, which this program has not

    bad, sheets = 0, []
    names = args.names or [n for slot in surfaces.MATS for n in surfaces.expected(slot) if surfaces.MASTER_OF.get(slot, surfaces.LIT) == surfaces.LIT]
    size = [int(x) for x in args.size.split("x")] if not args.check else [64, 48]
    for on, level, near in ([(0, 0, False), (1, 0, False), (1, 1, False), (1, 2, False), (1, 2, True)] if args.check else [(args.on, args.level, args.near)]):
        parts, _ = scene(size[0], size[1], near, 0.022 if near and args.check else 0.466)      # so small a picture must be a close one
        world = World(surfaces, folders, settings=dict(TOUCHES if args.touch or (args.check and not near) else {}, On=float(on), Level=float(level)), **parts)
        reads = {}
        if args.check:
            for name in surfaces.expected("Water"):
                try:
                    world.instance(name)
                    for link in every[surfaces.WATER].values():
                        world.get(link)
                except Trouble as error:
                    bad += 1
                    print("WRONG %s: %s" % (name, error))
        for name in names:
            world.instance(name)
            try:
                if args.check:
                    for what in outs:
                        world.get(outs[what])
                else:
                    picture = light(world, outs, near).reshape(size[1], size[0], 3)
                    model = world.get(outs["MP_ShadingModel"])[0]
                    print("%-18s %.1f reads a pixel, coat %.0f%%, soft %.0f%%, mean colour %s, rough %.2f" % (
                        name, world.reads, 100 * (model == 1).mean(), 100 * (model > 1).mean(), world.get(outs["MP_BaseColor"])[0].mean(0).round(3), world.get(outs["MP_Roughness"])[0].mean()))
                    sheets.append(picture)
                reads[name] = world.reads
            except Trouble as error:
                bad += 1
                print("WRONG %s (look %d, quality %d): %s" % (name, on, level, error))
        if args.check:
            ways = {"floors": [r for n, r in reads.items() if "_F" in n], "scenery": [r for n, r in reads.items() if "_W" in n],
                    "things": [r for n, r in reads.items() if "_F" not in n and "_W" not in n]}
            print("look %d, quality %d%s: %d instances; texture reads for a pixel: %s" % (on, level, " near" if near else "", len(reads), ", ".join(
                "%s %.1f (most %.1f)" % (k, float(np.mean(v)), max(v)) for k, v in ways.items() if v)))
    idle = {k: v for k, v in World.idle.items() if v}
    if idle:
        print("inputs that no instance used:", idle)
    if sheets:
        sys.path.insert(0, os.path.join(HERE, "blender"))
        import kit_textures
        kit_textures.write_png(args.out or "surfaces.png", np.concatenate(sheets, 0))
    print("CHECK FAILED: %d" % bad if bad else "OK")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
