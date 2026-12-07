# frozen_string_literal: true

module Morfo
  # Shared stdin tokenizer used by every read method in this gem. Mirrors
  # C++'s operator>> stream semantics: whitespace (spaces, tabs, newlines)
  # is just a delimiter, not a line boundary.
  #
  # One line is read at a time, with IO#gets, never all of stdin up front:
  # an eager read blocks until end of input however many lines have been
  # typed, while gets blocks only until the next newline.
  module Tokenizer
    # The tokens of the line in hand, and how many of them have been handed
    # out. A line is split once, by String#split, whose whitespace is \s:
    # ASCII only, so a Unicode space is part of a token.
    NONE = [].freeze
    private_constant :NONE
    @tokens = NONE
    @index = 0

    # Which $stdin the tokens above came from. Reading the global fresh on
    # every call is what lets a caller swap $stdin for a fixture (see
    # docs/architecture.md#testing); buffering would defeat that, so a swap
    # drops whatever is still buffered from the previous stream.
    @source = nil

    # What a gets returned past its first newline: a $stdin of the caller's
    # own, or a record separator of the caller's own, may hand out several
    # lines at once.
    @pending = nil

    # Takes the next line that holds a token. False at end of input.
    def self.fill
      unless @source.equal?($stdin)
        @source = $stdin
        @pending = nil
      end

      while (line = @pending || $stdin.gets)
        @pending = nil
        tokens = line.split
        # Where the line ends matters only between two tokens.
        if tokens.size > 1
          cut = line.byteindex("\n")
          if cut && cut + 1 < line.bytesize
            @pending = line.byteslice(cut + 1, line.bytesize - cut - 1)
            tokens = line.byteslice(0, cut).split
          end
        end
        next if tokens.empty?

        @tokens = tokens
        @index = 0
        return true
      end

      @tokens = NONE
      @index = 0
      false
    end
    private_class_method :fill

    # Reads the next whitespace-delimited token, skipping any leading
    # whitespace (including newlines) first.
    #
    # Raises EOFError at end of input rather than returning "", which
    # `"".to_i` would silently turn into a legitimate-looking 0.
    def self.next_token
      # The commonest call, kept to an index: past the last token of the
      # line it answers nil, and the next line is taken.
      if @source.equal?($stdin) && (token = @tokens[@index])
        @index += 1
        return token
      end
      raise EOFError, "morfo: end of input while reading a token" unless fill

      @index = 1
      @tokens[0]
    end

    # Reads the next +n+ tokens, over as many lines as they take, into an
    # Array, each cast. A token is taken before its cast is called, as when
    # they are read one by one.
    def self.next_tokens(n, cast)
      # The count converts as Array.new's does. No room is set aside for it:
      # the result grows with the tokens read, so a count far past the input
      # ends at the end of input.
      need = Integer.try_convert(n)
      raise TypeError, "no implicit conversion of #{n.class} into Integer" if need.nil?
      raise ArgumentError, "negative array size" if need.negative?

      out = []
      while out.size < need
        tokens = @tokens
        index = @index
        if index >= tokens.size || !@source.equal?($stdin)
          raise EOFError, "morfo: end of input while reading a token" unless fill

          next
        end
        @index = index + 1
        out << cast.call(tokens[index])
      end
      out
    end

    # Discards the next +n+ tokens, over as many lines as they take.
    def self.skip_tokens(n)
      raise TypeError, "Morfo.skip_input: the count must be an Integer, not #{n.inspect}" unless n.is_a?(Integer)

      need = n
      while need.positive?
        left = @tokens.size - @index
        if left.zero? || !@source.equal?($stdin)
          raise EOFError, "morfo: end of input while reading a token" unless fill

          next
        end
        taken = left < need ? left : need
        @index += taken
        need -= taken
      end
    end

    # Reads what is left of the line in hand, or the next non-blank line when
    # nothing is, and returns its tokens — mirrors C++'s
    # `std::getline(is >> std::ws, line)`, split.
    #
    # Raises EOFError at end of input, as next_token does.
    def self.next_line_tokens
      if @index >= @tokens.size || !@source.equal?($stdin)
        raise EOFError, "morfo: end of input while reading a line" unless fill
      end

      tokens = @index.zero? ? @tokens : @tokens.drop(@index)
      @index = @tokens.size
      tokens
    end
  end
end
