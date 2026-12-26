#!/bin/sh
# Rebuild app/fala/fala_font.h (needs python3 with fontTools and brotli).
cd "$(dirname "$0")" && python3 gen_font.py ../../app/fala/fala_font.h --icons icons.json --loose 3 --fit 0.004 \
  --asimovian "ABCDEFGHIKLMNOPRSTUVWabcdefghiklmnoprstuvwyz0123456789-+" \
  --hanken "ABCDEFGHIKLMNOPQRSTUVWYabcdefghijklmnopqrstuvwyz0123456789.-+>"
