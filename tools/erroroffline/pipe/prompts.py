#!/usr/bin/env python3
"""prompts.py [name] : the exact text to send for each take of day.json (paragraphs joined by an empty line)"""
import json,os,sys
D=json.load(open(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/day/day.json'))
for k,t in D['takes'].items():
    if len(sys.argv)<2 or sys.argv[1]==k:print(f'===== {k} ({t.get("voice") or t.get("kind")})\n'+('\n\n'.join(t['paras']) if 'paras' in t else t['prompt'])+'\n')
