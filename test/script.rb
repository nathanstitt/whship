#!/usr/bin/ruby


require 'socket'
t = TCPSocket.new('localhost', 9999 )
t.print [ 7,3 ].pack('Nc') + "nathan"

(0...1).each do | i |
    t.print [ 5,1,38344 ].pack('NcN')
    t.flush
    size=t.read( 4 ).unpack('N').first
#    puts "Size: " << size.to_s
    msg=t.read( size )

    pieces=msg.split(/\0/)
    pieces.each_index do | x |
	puts x.to_s + " : " + pieces[x]
    end
    x=13
    while x < pieces.size
	puts "#{pieces[x].to_i} : #{pieces[x+7].to_i}"
	t.print [ 9, 2, pieces[x].to_i, 0, 3 ].pack('NcNnn')
	x+=8
    end
    puts "\n\n\n"
end

t.close

