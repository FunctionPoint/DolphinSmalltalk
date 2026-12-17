; CallInEntries.asm: the entry points of calls into Smalltalk that take any
; arguments: the image's callback thunks (ExternalCallback) jump to
; CallInGenericEntry, which Dolphin.exe exports as GenericCallback (Vm.def),
; and the shared COM vtable's thunks (CallIn::InitializeVtable) jump to
; CallInVtableEntry. It's the VM's only assembler: such an entry point can't be
; written in C++, and MSVC has no inline assembler on x64.
;
; A thunk puts its number (the callback's id, or the vtable slot) in EAX and
; jumps here, leaving the call's arguments as the caller passed them (x64
; convention): the first four in RCX, RDX, R8 and R9, or for floating point
; arguments XMM0-3, and the rest on the stack after the 32-byte home space.
; The entry stores the four registers in the home space, which makes all the
; arguments contiguous 8-byte slots, and copies XMM0-3 into a CallbackArgs
; record (CallbackArgs.h) on its own frame. It then calls the C++ function
; with the number in ECX and the record's address in RDX, and returns its
; result, in RAX. The result's bits are copied to XMM0 too, as a caller that
; expects a double reads it there: a callback answers a Float as its 8 bytes,
; and a caller that expects an integer ignores XMM0.

EXTERN CallInGenericCallback:PROC
EXTERN CallInVirtualCallback:PROC

; The frame: 32 bytes of home space for the call, then the CallbackArgs record
; (48 bytes), and 8 more to keep the stack 16-byte aligned
FrameSize		EQU 88
ArgsRecord		EQU 32

CALLIN_ENTRY MACRO entryName, target
entryName PROC FRAME
	mov		[rsp+8], rcx
	mov		[rsp+16], rdx
	mov		[rsp+24], r8
	mov		[rsp+32], r9
	sub		rsp, FrameSize
	.allocstack FrameSize
	.endprolog

	lea		rdx, [rsp+FrameSize+8]			; The first argument's slot
	mov		[rsp+ArgsRecord], rdx			; CallbackArgs::slots
	movsd	QWORD PTR [rsp+ArgsRecord+8], xmm0	; CallbackArgs::xmm
	movsd	QWORD PTR [rsp+ArgsRecord+16], xmm1
	movsd	QWORD PTR [rsp+ArgsRecord+24], xmm2
	movsd	QWORD PTR [rsp+ArgsRecord+32], xmm3
	mov		QWORD PTR [rsp+ArgsRecord+40], 0	; CallbackArgs::outer

	mov		ecx, eax
	lea		rdx, [rsp+ArgsRecord]
	call	target
	movq	xmm0, rax

	add		rsp, FrameSize
	ret
entryName ENDP
ENDM

_TEXT SEGMENT

; LRESULT CallInGenericEntry( ... ), with the callback's id in EAX
CALLIN_ENTRY CallInGenericEntry, CallInGenericCallback

; LRESULT CallInVtableEntry( this, ... ), with the vtable slot in EAX
CALLIN_ENTRY CallInVtableEntry, CallInVirtualCallback

_TEXT ENDS
END
