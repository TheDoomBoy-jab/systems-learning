# GOT and PLT

Notes on LiveOverflow's [Global Offset Table and Procedure Linkage Table](https://www.youtube.com/watch?v=kUk5pw4w0h4).

In one sentence: **your program doesn't know where `puts` lives, so it calls through a table that gets filled in while the program runs.**

## The problem

`printf` and `puts` live in libc, a separate file that is loaded when your program starts. That keeps your program small and lets libc be updated without recompiling it.

But a `call` instruction needs an address, and libc can land somewhere different on every run. So what address should the compiler write?

## The idea: a phone book

You want to call a friend whose number keeps changing. Instead of memorising it, you memorise **which line of your phone book it's on**. That line never moves, only the number written there does.

- **GOT** (Global Offset Table) is the phone book: a table of addresses, one slot per outside function.
- **PLT** (Procedure Linkage Table) is a tiny piece of code per function that says "jump to whatever address is in my slot".

Your code always calls the PLT, because its place is known when the program is built.

## The first call is special

At the start, the slot doesn't hold the real address. It is usually filled in only when first needed, which is called **lazy binding**.

First call to `puts`:

1. Your code calls the PLT piece for `puts`.
2. It jumps to the address in the GOT slot, which just points back to the next line of the PLT.
3. That line pushes a number meaning "I need function 0" and jumps to a helper, `_dl_runtime_resolve`.
4. The helper finds the real `puts`, **writes its address into the slot**, and runs it.

Second call: the PLT jumps to the slot, which now leads straight to `puts`.

## The same thing in plain C

From [toy.c](toy.c):

```c
static void (*got_puts)(const char *) = find_puts; /* GOT slot */

static void find_puts(const char *s) {  /* the helper */
    got_puts = real_puts;               /* fill in the slot */
    got_puts(s);                        /* finish the call */
}

static void plt_puts(const char *s) { got_puts(s); } /* PLT */
```

So a GOT slot is just a **function pointer** that starts at the helper and then gets replaced.

[look.c](look.c) prints the real slot for `puts` in a Linux program. One run gave:

```
before first call: 0x401036        (still inside the program)
after first call:  0x7f7c77c879d0  (real puts, in libc)
after second call: 0x7f7c77c879d0  (no lookup this time)
```

## Why hackers care

- **Changing a slot:** if a bug lets an attacker write to any memory address, they can change the number in the phone book. The next call to `puts` then goes wherever they chose.
- **Reading a slot:** it reveals where `puts` is right now. Distances inside one libc version are fixed, so that gives away where everything else in libc is. This defeats ASLR, which places libc at a random address.
- **When a function never returns:** overwriting the return address on the stack is useless if the function calls `exit()`. Changing the GOT slot for `exit` still works.

## Beyond the video

- The video says the disassembler turned `printf` into `puts`. It was really the **compiler**, because the text was constant and ended in a newline.
- Many Linux systems now fill in every slot at startup and then make the table read-only, which blocks the overwriting trick. That is why `look.c` needs the special flags below.
- `dlopen` and `dlsym`, which plugin systems use, are the do-it-yourself version: you ask for the address and keep the function pointer yourself.

## Run it

`toy.c` runs anywhere:

```
cc toy.c -o toy && ./toy
```

`look.c` needs x86-64 Linux:

```
gcc -no-pie -fcf-protection=none -Wl,-z,lazy,-z,norelro look.c -o look && ./look
```
