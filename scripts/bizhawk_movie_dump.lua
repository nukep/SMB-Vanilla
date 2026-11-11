-- Record the controller inputs and RAM at the start of each NMI call.
-- Writes to movie-buttons.txt and movie-ram.txt.
-- Useful for testing!
-- The recording produced by this script excludes lag frames. Movies for emulators include lag frames, which is why we can't just read these movies directly in the port.

-- Instructions:
-- 1. Load a movie into Bizhawk with the game loaded. The game should be paused on the first frame.
-- 2. Load this script (Tools -> Lua Console, Open script). Make sure it's active.
-- 3. Unpause the game.
-- 4. Watch the playthrough, then pause when it's done. Stop the script.
-- 5. You have two new files!

GAME = 'SMB1'
-- GAME = 'SMB2J'

file = io.open("movie-buttons.txt", "wb")
fileram = io.open("movie-ram.bin", "wb")

function write_button(chr, v)
    if v then
        file:write(chr);
    else
        file:write('.');
    end;
end;
function write_zeros(n)
    fileram:write(string.rep("\0", n));
end

-- called at the beginning of NMI
function on_nmi(_addr, _val, _flags)
    buttons = joypad.getwithmovie(1);

    write_button("U", buttons.Up);
    write_button("D", buttons.Down);
    write_button("L", buttons.Left);
    write_button("R", buttons.Right);
    write_button("B", buttons.B);
    write_button("A", buttons.A);
    write_button("S", buttons.Select);
    write_button("T", buttons.Start);
    file:write('\n');
    file:flush();

    rambytes = memory.read_bytes_as_binary_string(0, 0x800);
    -- zero out $00-$07 (internal temporary "registers")
    write_zeros(8);
    fileram:write(rambytes:sub(0x0008+1,0x160));
    -- and $160-$1FF (stack).
    write_zeros(0x200-0x160);
    fileram:write(rambytes:sub(0x0200+1,0x800));
    fileram:flush();
end;

if GAME == 'SMB1' then
    event.on_bus_exec(on_nmi, 0x8082);
else
    event.on_bus_exec(on_nmi, 0x60a0);
end;

while (true) do
  emu.frameadvance();
end;
