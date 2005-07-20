#!/usr/bin/ruby

NEWSO=1
SETNAME=3
SET_PICKED_QTY=2
QTY_SET_RESULT=4
LIST_SOS=5

ITEM_NO_FIND=65535
require 'socket'
require 'thread'

Thread.abort_on_exception = true
mutex = Mutex.new





devname='Testing'
sock = TCPSocket.new('localhost', 9999 )
#sock.print [ 7, SETNAME ].pack('Nc') + devname
#puts 'Set name to ' + devname

sock.print [ 0,LIST_SOS ].pack( 'Nc' )
sock.flush
	
m=sock.read( 5 )
#.unpack('NC')
#puts size
#puts command
#msg=sock.read( size )

m.each_byte{ |b| print b.to_s + ' ' }
puts

__END__

def handle_msg( devname, msg, items, lastitem, lastqty, newqty )
    (command,remainder)=msg.unpack( 'Ca*' )
    if command == QTY_SET_RESULT
	setqty = remainder.unpack('n').first
	items[ lastitem ] = setqty
	if newqty != setqty
	    puts "#{devname} set #{lastitem} from #{lastqty} to #{newqty} failed. Should be #{setqty}"
	else
	    puts "#{devname} set #{lastitem}  from #{lastqty} to #{newqty}  success."
	end
    elsif command == SET_PICKED_QTY
	(orderid,itemid,setqty,client)=remainder.unpack('NNnZ*')
	if ( orderid == 38344 )
	    puts "#{devname} mke #{itemid} to #{setqty} for #{client}"
	    items[itemid]=setqty
	else
	    puts "Was told to change qty on Unkown Order ID: #{orderid} to #{setqty} for item #{itemid}"
	end
    else
	puts "#{devname} Unkown Command Byte: #{command} recieved"
    end

end

threads=Array.new
i=0
(0...13).each do | threadnum |
    puts Thread.object_id.to_s + ' : ' +  'New thread'
    Kernel.fork do
	devname="device"+threadnum.to_s
	threadnum+=1
	sock = TCPSocket.new('localhost', 9999 )
	sleep rand(30)

	sock.print [ 8, SETNAME ].pack('Nc') + devname
	puts 'Set name to ' + devname


	sock.print [ 5,LIST_SOS ].pack( 'Nc' )
	
	size=sock.read( 4 ).unpack('N').first
	msg=sock.read( size )

	msg.split(/\0/).each{|el| print el + ' : ' }
	puts
exit 0;
	sock.print [ 9,NEWSO,38344 ].pack('NcN')
	sock.flush
	items=Hash.new
	size=sock.read( 4 ).unpack('N').first
	msg=sock.read( size )

	#     msg.each_byte{ | b | print b.to_s + ' ' }
	#     puts
	( num,custno,taken_on,total,comments,bill_name,bill_l1, bill_l2,bill_l3,ship_name,ship_l1, ship_l2,ship_l3,remainder ) = msg.unpack( 'Z*Z*Z*Z*Z*Z*Z*Z*Z*Z*Z*Z*Z*a*' )
	while ! remainder.empty?
	    ( id, req, picked, shipped, code, descrip, uprice, eprice,bin, remainder ) = remainder.unpack( 'NnnnZ*Z*Z*Z*Z*a*' )
	    puts id.to_s
	    items[ id ] = picked
	end

 	(0..1).each do | sc |
 	    items.each do | itemid, lastqty |
		newqty=rand(88)+1
		puts  "#{devname} Set #{itemid} from #{lastqty} to #{newqty}.... "
		sock.print [ 9, SET_PICKED_QTY, itemid , lastqty, newqty ].pack('NcNnn')

		socks = IO.select( [sock], nil, nil, 2 )
		if socks
		    readsock=socks.first.first
		    size=readsock.read( 4 ).unpack('N').first
		    msg=readsock.read( size )
		    while( msg ) do
			handle_msg( devname, msg, items, itemid, lastqty, newqty )
			if msg.size > size
			    size=readsock.read( 4 ).unpack('N').first
			    msg=readsock.read( size )
			else
			    msg=nil
			end
		    end
		end


	    end
	    
	end

	sock.close

    end
  
end

Process.wait
