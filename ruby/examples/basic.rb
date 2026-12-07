# frozen_string_literal: true

# https://www.hackerrank.com/challenges/plus-minus/problem?isFullScreen=true
#
#   ruby -Ilib examples/basic.rb < input.txt

require "morfo"

def main
  Morfo.skip_input_ln
  arr = Morfo.readln(Integer)
  ratios = plus_minus(arr)
  print_ratios(ratios)
end

# n: length of arr
# T: O(n)
# S: O(1) extra space
def plus_minus(arr)
  n = arr.length.to_f
  [arr.count(&:positive?) / n, arr.count(&:negative?) / n, arr.count(&:zero?) / n]
end

def print_ratios(ratios)
  ratios.each { puts format("%.6f", it) }
end

main if __FILE__ == $PROGRAM_NAME
