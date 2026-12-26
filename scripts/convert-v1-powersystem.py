#!/usr/bin/env python3
"""Convert a power system from the application's first XML format to the current one.

Usage: convert-v1-powersystem.py OLD.xml NEW.xml [--name NAME]

The first format (used until October 2013) has <id>, <shconductance>,
<v_steadystate> and the like; the current one, checked by
app/resources/xml/schemas/powersystem.xsd, has <extId>, <Gsh>, <V>. The
mapping follows the commits that changed the format (5630a7c, 5b9b909 and
f53383b) and the files converted by hand at the time:

- The slack bus (<slackBus>) becomes type 0. A bus with a generator whose
  voltage regulator is on (<avr>1</avr>) becomes a PV bus (type 1) whose V
  is that generator's <vsetpoint>; every other bus is PQ (type 2).
- A bus's P and Q are the generation minus the load at it.
- A branch's <susceptance> is split equally between its two ends (Bfrom,
  Bto), as the old Branch::set_b() did.
- Generator and load parameters keep their meaning under new names;
  <mechanical_starting_time> becomes M.

Fields the current format cannot hold make the conversion fail rather than
lose them silently: a series capacitance, transformer tap settings, or a
load or generator that is switched off. Names of loads and the
power system's description are dropped; the description is kept as an XML
comment.
"""

import argparse
import math
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


def text(element, path, default=None):
    node = element.find(path)
    if node is None or node.text is None or not node.text.strip():
        if default is None:
            raise ValueError(f"missing <{path}> in <{element.tag}>")
        return default
    return node.text.strip()


def number(element, path, default=None):
    return float(text(element, path, None if default is None else str(default)))


def integer(element, path, default=None):
    value = number(element, path, default)
    if value != int(value):
        raise ValueError(f"<{path}> in <{element.tag}> is not an integer: {value}")
    return int(value)


def fmt(value):
    return f"{value:.12f}"


def convert(old_path, name=None):
    root = ET.parse(old_path).getroot()
    if root.find("buses/bus/extId") is not None:
        raise ValueError("already in the current format")
    info = root.find("info")
    slack_bus = integer(info, "slackBus")

    buses = root.findall("buses/bus")
    branches = root.findall("branches/branch")
    gens = root.findall("generators/generator")
    loads = root.findall("loads/load")

    bus_ids = [integer(b, "id") for b in buses]
    if slack_bus not in bus_ids:
        raise ValueError(f"slack bus {slack_bus} is not one of the buses")
    power = {i: [0.0, 0.0] for i in bus_ids}
    setpoint = {}
    for g in gens:
        if integer(g, "status") != 1:
            raise ValueError(f"generator {integer(g, 'id')} is switched off")
        bus = integer(g, "atbus")
        power[bus][0] += number(g, "generation/pgen")
        power[bus][1] += number(g, "generation/qgen")
        if integer(g, "avr") == 1:
            setpoint[bus] = number(g, "vsetpoint")
    for load in loads:
        if integer(load, "status") != 1:
            raise ValueError(f"load {integer(load, 'id')} is switched off")
        bus = integer(load, "atbus")
        power[bus][0] -= number(load, "pdemand")
        power[bus][1] -= number(load, "qdemand")

    out = ['<?xml version="1.0" encoding="UTF-8" ?>',
           '<powersystem xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance">']
    description = text(info, "description", "").replace("--", "- -")
    out.append(f"<!-- Converted from {Path(old_path).name} by "
               f"scripts/convert-v1-powersystem.py"
               + (f". Description: {description}" if description else "") + " -->")
    out += ["<info>",
            f"\t<name> {name or text(info, 'name', Path(old_path).stem)} </name>",
            f"\t<baseMVA> {fmt(number(info, 'baseMVA'))} </baseMVA>",
            f"\t<baseFreq> {fmt(number(info, 'baseFreq'))} </baseFreq>",
            "</info>", "<buses>"]
    for b in buses:
        i = integer(b, "id")
        kind = 0 if i == slack_bus else 1 if i in setpoint else 2
        v = setpoint.get(i, number(b, "v_steadystate"))
        out += ["\t<bus>",
                f"\t\t<extId> {i} </extId>",
                f"\t\t<name> {text(b, 'name', f'bus{i}')} </name>",
                f"\t\t<type> {kind} </type>",
                f"\t\t<Gsh> {fmt(number(b, 'shconductance'))} </Gsh>",
                f"\t\t<Bsh> {fmt(number(b, 'shsusceptance'))} </Bsh>",
                f"\t\t<baseKV> {fmt(number(b, 'baseKV'))} </baseKV>",
                f"\t\t<P> {fmt(power[i][0])} </P>",
                f"\t\t<Q> {fmt(power[i][1])} </Q>",
                f"\t\t<V> {fmt(v)} </V>",
                f"\t\t<theta> {fmt(number(b, 'th_steadystate', 0))} </theta>",
                "\t</bus>"]
    out += ["</buses>", "", "<branches>"]
    for br in branches:
        i = integer(br, "id")
        if number(br, "series_capacitance", 0) != 0:
            raise ValueError(f"branch {i} has a series capacitance")
        for tap in ("xratio_tap", "xshift_tap"):
            if number(br, tap, 0) != 0:
                raise ValueError(f"branch {i} has a transformer tap setting")
        b = number(br, "susceptance")
        out += ["\t<branch>",
                f"\t\t<extId> {i} </extId>",
                f"\t\t<status> {integer(br, 'status')} </status>",
                f"\t\t<fromBusExtId> {integer(br, 'frombus')} </fromBusExtId>",
                f"\t\t<toBusExtId> {integer(br, 'tobus')} </toBusExtId>",
                f"\t\t<R> {fmt(number(br, 'resistance'))} </R>",
                f"\t\t<X> {fmt(number(br, 'reactance'))} </X>",
                f"\t\t<Bfrom> {fmt(b / 2)} </Bfrom>",
                f"\t\t<Bto> {fmt(b / 2)} </Bto>",
                f"\t\t<Gfrom> {fmt(0)} </Gfrom>",
                f"\t\t<Gto> {fmt(0)} </Gto>",
                f"\t\t<Xratio> {fmt(number(br, 'xratio', 0))} </Xratio>",
                f"\t\t<Xshift> {fmt(number(br, 'xshift', 0))} </Xshift>",
                "\t</branch>"]
    out += ["</branches>", "", "<generators>"]
    dynamic = [("xl", "leakage_reactance"), ("ra", "armature_resistance"),
               ("xd", "synchronous_direct_reactance"),
               ("xd_1", "transient_direct_reactance"),
               ("xd_2", "subtransient_direct_reactance"),
               ("Td0_1", "transient_direct_time_const"),
               ("Td0_2", "subtransient_direct_time_const"),
               ("xq", "synchronous_quadrature_reactance"),
               ("xq_1", "transient_quadrature_reactance"),
               ("xq_2", "subtransient_quadrature_reactance"),
               ("Tq0_1", "transient_quadrature_time_const"),
               ("Tq0_2", "subtransient_quadrature_time_const"),
               ("M", "mechanical_starting_time"), ("D", "damping_coefficient")]
    for g in gens:
        i = integer(g, "id")
        bus = integer(g, "atbus")
        model = integer(g, "dynamic/model")
        if not 2 <= model <= 10:  # GENMODEL_0p0 to GENMODEL_3p3 in generator.h
            raise ValueError(f"generator {i} has an unknown model {model}")
        out += ["\t<generator>",
                f"\t\t<extId> {i} </extId>",
                f"\t\t<status>1</status>",
                f"\t\t<name> {text(g, 'name', f'gen{i}')} </name>",
                f"\t\t<busExtId> {bus} </busExtId>",
                f"\t\t<Pgen> {fmt(number(g, 'generation/pgen'))} </Pgen>",
                f"\t\t<Qgen> {fmt(number(g, 'generation/qgen'))} </Qgen>",
                # The steady-state voltage is computed by the power flow
                f"\t\t<Vss_real> {fmt(1)} </Vss_real>",
                f"\t\t<Vss_imag> {fmt(0)} </Vss_imag>",
                f"\t\t<model> {model} </model>"]
        out += [f"\t\t<{new}> {fmt(number(g, 'dynamic/' + old))} </{new}>"
                for new, old in dynamic]
        out.append("\t</generator>")
    out += ["</generators>", "", "<loads>"]
    for load in loads:
        out += ["\t<load>",
                f"\t\t<extId> {integer(load, 'id')} </extId>",
                f"\t\t<busExtId> {integer(load, 'atbus')} </busExtId>",
                f"\t\t<Pdemand> {fmt(number(load, 'pdemand'))} </Pdemand>",
                f"\t\t<Qdemand> {fmt(number(load, 'qdemand'))} </Qdemand>",
                f"\t\t<Vss_real> {fmt(1)} </Vss_real>",
                f"\t\t<Vss_imag> {fmt(0)} </Vss_imag>",
                f"\t\t<Vexpa> {fmt(number(load, 'v_exp_a'))} </Vexpa>",
                f"\t\t<Vexpb> {fmt(number(load, 'v_exp_b'))} </Vexpb>",
                f"\t\t<kpf> {fmt(number(load, 'k_p_f'))} </kpf>",
                f"\t\t<kqf> {fmt(number(load, 'k_q_f'))} </kqf>",
                "\t</load>"]
    out += ["</loads>", "", "</powersystem>", ""]
    if any(not math.isfinite(p) for pq in power.values() for p in pq):
        raise ValueError("a bus power is not finite")
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("old", help="power system in the first format")
    parser.add_argument("new", help="file to write, in the current format")
    parser.add_argument("--name", help="name of the power system (default: the old file's)")
    args = parser.parse_args()
    try:
        result = convert(args.old, args.name)
    except (ValueError, ET.ParseError) as error:
        sys.exit(f"{args.old}: {error}")
    Path(args.new).write_text(result, encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
