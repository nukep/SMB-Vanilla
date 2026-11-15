# Technical debt

Here are some topics relating to the technical debt of this project.


## Renaming things in general

I want to make code cross-referencable to disassemblies.
This requirement has made it difficult to rename variables and subroutines that I believe make the code harder to understand.

I'm unsure what's the best approach. Some possible ideas:

a) Annotate the doppelganger name in function comments
  - Pro: self-evident
  - Con: noise for those who don't need to cross-reference
  - Con: would lead to doing the same for other existing disassemblies

b) Create a separate manifest somewhere and have a tool that's able to search it for us
  - Pro: structured, scriptable
  - Pro: doesn't clutter code comments with info that might be irrelevant to casual hackers
  - Con: can easily be overlooked or bitrotted. "you just moved the problem out of sight"
  - Con: requires creating two tools: one to validate C functions against the manifest, and another to do the searching
  - Con: those who cross-reference experience extra friction with tooling


## Separate common.c

It's over 10K lines of code!

I had previously separated it out into area.c and common_sound.c, but the remaining code is harder.

The rest of it seems to have high coupling. When I separated out area.c, I had done a callgraph analysis to show modularity classes, which showed the high coupling. The area decoding was the only thing remaining that wasn't highly coupled.

Players and enemies (actors) could also potentially be separated, but it's a majority (80% or so) of the code. Separating it as one module would create a Jane-Jetson-Takes-Wallet situation.

I believe that looking at the callgraph is probably inadequate here. The enemy (actor) code is mostly polymorphic (via jumptables, detecting classes of actors), so I think we need to attack it that way.


## Remove compile-time modes for SMB1 and SMB2J

Early on, I had hoped that differences in behavior between SMB1 and SMB2J could be configured at runtime.
Later on, as the complexity became evident, I settled on compile-time with `#ifdef SMB1_MODE` and `#ifdef SMB2J_MODE`.

Several jumptables and enum variants are rearranged in SMB2J. For example, the metatile `MT_COIN` is 0xC2 in SMB1, but 0xC3 in SMB2J. This has been canonicalized in this port, but there are other remaining examples of code like this.
