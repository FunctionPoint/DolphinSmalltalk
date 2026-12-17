// CompilerInlinedMessages.cpp: the part of class Compiler (Compiler.h) that
// parses the messages it inlines instead of sending them: ifTrue:, ifFalse:
// and their combinations, and:, or:, ifNil:, ifNotNil: and their combinations,
// whileTrue:, whileFalse: and their unary forms, repeat, to:do:, to:by:do: and
// timesRepeat:. When their arguments are literal blocks, the compiler
// generates the conditional jumps and loops in place, and the blocks become
// optimised scopes of the enclosing method or block, with no block object of
// their own. Where the inlined code needs a temporary of its own (the loop
// counter of to:do: and to:by:do:), its name starts with a space, so it can't
// clash with the user's temporaries.

#include "pch.h"
#include "Environment.h"
#include "VmApi.h"

#include "Compiler.h"

template bool Compiler::ParseWhileLoop<true>( const ip_t, const TextRange& );
template bool Compiler::ParseWhileLoop<false>( const ip_t, const TextRange& );
template bool Compiler::ParseWhileLoopBlock<true>( const ip_t, const TextRange&, const TextRange& );
template bool Compiler::ParseWhileLoopBlock<false>( const ip_t, const TextRange&, const TextRange& );

///////////////////////////////////////////////////////////////////////////////
// When inlining code the compiler sometimes has to generate temporaries. It prefixes
// these with a space so that the names cannot possibly clash with user defined temps
static const char8_t eachTempName[] = GENERATED_TEMP_START u8"each";

///////////////////////////////////////////////////////////////////////////////

void Compiler::PopOptimizedScope( textpos_t textStop )
{
	PopScope( textStop );
}

bool Compiler::ParseZeroArgOptimizedBlock()
{
	PushOptimizedScope();
	ParseOptimizeBlock( 0 );
	bool isEmpty = m_pCurrentScope->IsEmptyBlock();
	PopOptimizedScope( ThisTokenRange().m_stop );
	NextToken();
	return isEmpty;
}

bool Compiler::ParseIfTrue( const TextRange& messageRange )
{
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( InternSymbol( u8"ifTrue:" ) ) );
		return false;
	}

	ip_t condJumpMark = GenJumpInstruction( OpCode::LongJumpIfFalse );
	AddTextMap( condJumpMark, messageRange );

	ParseZeroArgOptimizedBlock();

	// Need to jump over the false block at end of true block
	ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );
	ip_t elseMark = m_codePointer;

	if( strcmp( (LPCSTR) ThisTokenText(), "ifFalse:" ) == 0 ) {
		// An else block exists
		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifTrue:ifFalse:", messageRange, LiteralType::ReferenceOnly );

		NextToken();

		ParseZeroArgOptimizedBlock();
	} else {
		// When #ifFalse: branch is missing, value of expression if condition false is nil

		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifTrue:", messageRange, LiteralType::ReferenceOnly );

		GenInstruction( OpCode::ShortPushNil );
	}

	SetJumpTarget( jumpOutMark, GenNop() );

	// Now the jump on condition
	SetJumpTarget( condJumpMark, elseMark );

	return true;
}

bool Compiler::ParseIfFalse( const TextRange& messageRange )
{
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( InternSymbol( u8"ifFalse:" ) ) );
		return false;
	}

	ip_t condJumpMark = GenJumpInstruction( OpCode::LongJumpIfTrue );
	AddTextMap( condJumpMark, messageRange );

	ParseZeroArgOptimizedBlock();

	// Need to jump over the false block at end of true block
	ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );
	ip_t elseMark = m_codePointer;

	if( strcmp( (LPCSTR) ThisTokenText(), "ifTrue:" ) == 0 ) {
		// An else block exists

		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifFalse:ifTrue:", messageRange, LiteralType::ReferenceOnly );

		NextToken();

		ParseZeroArgOptimizedBlock();
	} else {
		// When ifTrue: branch is missing, value of expression if condition false is nil

		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifFalse:", messageRange, LiteralType::ReferenceOnly );

		// N.B. We used (pre 5.5) to reorder the "blocks" to take advantage of the shorter jump on false
		// instruction (i.e. we put the empty true block first), but it turns out that this
		// apparent optimization is actually a bad idea since it seems to reduce the effectiveness
		// of the peephole optimizer. Here are some stats from an image with 34319 methods:
		//
		//	Methods affected:			1276
		//	Shorter with inversion:		182
		//	Shorter without inversion:	849 (1)
		//	Size of bytecodes with:		60268
		//	Size of bytecodes without:	58564 (2)
		//
		// i.e. more methods are lengthened by the apparent optimization than without it (1), and
		// the overall size of the methods is actually increased in most cases (2).

		GenInstruction( OpCode::ShortPushNil );
	}

	SetJumpTarget( jumpOutMark, GenNop() );

	// Now the jump on condition
	SetJumpTarget( condJumpMark, elseMark );

	return true;
}

bool Compiler::ParseAndCondition( const TextRange& messageRange )
{
	ObjectPtr oteSelector = AddSymbolToFrame( u8"and:", messageRange, LiteralType::ReferenceOnly );

	// Assume we can reorder blocks to allow us to use the smaller
	// jump on false instruction.
	//

	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	// If the receiver is false, then the whole expression is false, so
	// jump over (shortcut) the block argument
	ip_t branchMark = GenJumpInstruction( OpCode::LongJumpIfFalse );
	AddTextMap( branchMark, messageRange );

	textpos_t blockStart = ThisTokenRange().m_start;
	if( ParseZeroArgOptimizedBlock() ) {
		CompileError( TextRange( blockStart, LastTokenRange().m_stop ), ParseError::EmptyConditionBlock, ToOop( oteSelector ) );
		return false;
	}

	ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );

	SetJumpTarget( branchMark, GenInstruction( OpCode::ShortPushFalse ) );
	SetJumpTarget( jumpOutMark, GenNop() );

	return true;
}

bool Compiler::ParseOrCondition( const TextRange& messageRange )
{
	ObjectPtr oteSelector = AddSymbolToFrame( u8"or:", messageRange, LiteralType::ReferenceOnly );

	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	// Note "reordering" to allow us to use the smaller
	// jump on false instruction. In the case of #or: this
	// seems to be worth doing, even if it isn't for #ifFalse:. It does
	// result in a small overall size reduction. Which has a speed
	// advantage is difficult to say.
	//
	ip_t branchMark = GenJumpInstruction( OpCode::LongJumpIfFalse );
	AddTextMap( branchMark, messageRange );

	GenInstruction( OpCode::ShortPushTrue );
	ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );

	ip_t ifFalse = m_codePointer;
	textpos_t blockStart = ThisTokenRange().m_start;
	if( ParseZeroArgOptimizedBlock() ) {
		CompileError( TextRange( blockStart, LastTokenRange().m_stop ), ParseError::EmptyConditionBlock, ToOop( oteSelector ) );
		return false;
	}

	if( m_ok ) {
		SetJumpTarget( branchMark, ifFalse );
		SetJumpTarget( jumpOutMark, GenNop() );
	}

	return true;
}

bool Compiler::ParseIfNotNilBlock()
{
	if( !ThisTokenIsBinary( '[' ) ) {
		CompileError( ParseError::ExpectLiteralBlock );
		return false;
	}

	PushOptimizedScope();

	// We now allow either zero or one arguments to the ifNotNil: block
	// ParseOptimizeBlock(1);

	textpos_t nTextStart = ThisTokenRange().m_start;

	_ASSERTE( IsInOptimizedBlock() );

	// Generate the body code for an optimized block
	NextToken();
	argcount_t argc = 0;
	while( m_ok && ThisTokenIsSpecial( ':' ) ) {
		if( NextToken() == LexToken::NameConst ) {
			argc++;
			CheckTemporaryName( ThisTokenText(), ThisTokenRange(), true );
			if( m_ok ) {
				TempVarRef* pValueTempRef = AddOptimizedTemp( ThisTokenText(), ThisTokenRange() );
				GenPopAndStoreTemp( pValueTempRef );
			}
			NextToken();
		} else
			CompileError( ParseError::ExpectVariable );
	}

	switch( argc ) {
	case 0:
		// Zero arg block, we don't need the implicit arg so just discard it
		GenPopStack();
		break;

	case 1:
		m_ok = m_ok && ThisTokenIsBinary( TEMPS_DELIMITER );
		NextToken();
		break;

	default:
		CompileError( TextRange( nTextStart, ThisTokenRange().m_stop ), ParseError::TooManyIfNotNilBlockArgs );
		break;
	}

	if( m_ok ) {
		// Temporarily commented out for interim release
		ParseTemporaries();

		ParseBlockStatements();
		if( m_ok && ThisToken() != LexToken::CloseSquare )
			CompileError( TextRange( nTextStart, LastTokenRange().m_stop ), ParseError::BlockNotClosed );
	}

	PopOptimizedScope( ThisTokenRange().m_stop );
	NextToken();

	return argc != 0;
}

bool Compiler::ParseIfNilBlock( bool noPop )
{
	PushOptimizedScope();
	if( !noPop )
		// Pop off the implicit argument, which is not needed
		GenPopStack();
	ParseOptimizeBlock( 0 );
	PopOptimizedScope( ThisTokenRange().m_stop );
	NextToken();
	return m_ok;
}

/*
Inlined forms of #ifNil:[ifNotNil:] and #ifNotNil:[ifNil:]

1) ifNil:

		dup
		jmp ifNotNil @notNil
		pop
		[block code]
	@notNil

2) ifNil:ifNotNil:
		dup
		jmp ifNotNil @notNil
		pop
		[ifnil block]
		jmp @exit
	@notNil
		pop'n'store temp
		[if not nil block]
	@exit

3) #ifNotNil:
		dup
		jmp ifNil @nil
		pop'n'store temp
		[if not nil block]
	@nil

4) #ifNotNil:#ifNil:
		dup
		jmp ifNil @nil
		pop 'n' store temp
		[if not nil block]
		jmp @exit
	@nil
		pop
		[if nil block]
	@exit
*/

bool Compiler::ParseIfNil( const TextRange& messageRange, textpos_t exprStartPos )
{
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( InternSymbol( u8"ifNil:" ) ) );
		return false;
	}

	ip_t dupMark = GenDup();

	BreakPoint();

	// We're going to add a pop and jump on condition instruction here
	// Its a forward jump, so we need to patch up the target later
	const ip_t popAndJumpMark = GenJumpInstruction( OpCode::LongJumpIfNotNil );
	const size_t mapEntry = AddTextMap( popAndJumpMark, exprStartPos, LastTokenRange().m_stop );

	ParseIfNilBlock( false );

	ip_t ifNotNilMark;

	if( strcmp( (LPCSTR) ThisTokenText(), "ifNotNil:" ) == 0 ) {
		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifNil:ifNotNil:", messageRange, LiteralType::ReferenceOnly );

		// Generate the jump out instruction (forward jump, so target not yet known)
		ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );

		// Mark first instruction of the "else" branch
		ifNotNilMark = m_codePointer;

		// #ifNil:ifNotNil: form
		NextToken();

		bool hasArg = ParseIfNotNilBlock();

		// Be careful, may not actually be a literal block there
		if( m_ok ) {
			// If the ifNotNil: block does not need an argument, we can patch out the Dup
			// and corresponding pop
			if( !hasArg ) {
				UngenInstruction( dupMark );
				_ASSERTE( m_bytecodes[ popAndJumpMark + LengthOfByteCode( OpCode::LongJumpIfFalse ) ].Opcode() == OpCode::PopStackTop );
				UngenInstruction( popAndJumpMark + LengthOfByteCode( OpCode::LongJumpIfFalse ) );
				_ASSERTE( m_bytecodes[ ifNotNilMark ].Opcode() == OpCode::PopStackTop );
				UngenInstruction( ifNotNilMark );
			}

			// Set unconditional jump at the end of the ifNil to jump over the "else" branch to a Nop
			SetJumpTarget( jumpOutMark, GenNop() );
		}
	} else {
		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifNil:", messageRange, LiteralType::ReferenceOnly );

		// No "else" branch, but we still need an instruction to jump to
		ifNotNilMark = GenNop();
	}

	if( m_ok ) {
		// Conditional jump to the "else" branch (or the Nop if no else branch)
		SetJumpTarget( popAndJumpMark, ifNotNilMark );

		if( mapEntry != -1 )
			m_textMaps[ mapEntry ].m_stop = LastTokenRange().m_stop;
	}

	return true;
}

bool Compiler::ParseIfNotNil( const TextRange& messageRange, textpos_t exprStartPos )
{
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectMonadicOrNiladicBlockArg, ToOop( InternSymbol( u8"ifNotNil:" ) ) );
		return false;
	}

	ip_t dupMark = GenDup();
	BreakPoint();

	// We're going to add a pop and jump on condition instruction here
	// Its a forward jump, so we need to patch up the target later
	const ip_t popAndJumpMark = GenJumpInstruction( OpCode::LongJumpIfNil );
	AddTextMap( popAndJumpMark, exprStartPos, LastTokenRange().m_stop );

	bool hasArg = ParseIfNotNilBlock();

	// If the ifNotNil: block did not have any arguments, then we do not need the Dup, and we also
	// need to patch out the corresponding pop.
	if( !hasArg ) {
		UngenInstruction( dupMark );
		UngenInstruction( popAndJumpMark + LengthOfByteCode( OpCode::LongJumpIfTrue ) );
	}

	ip_t ifNilMark;

	// Has an #ifNil: branch?
	if( strcmp( (LPCSTR) ThisTokenText(), "ifNil:" ) == 0 ) {
		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifNotNil:ifNil:", messageRange, LiteralType::ReferenceOnly );

		// Generate the jump out instruction (forward jump, so target not yet known)
		ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );

		// Mark first instruction of the "else" branch
		ifNilMark = m_codePointer;

		// ifNotNil:ifNil: form
		NextToken();

		ParseIfNilBlock( !hasArg );

		SetJumpTarget( jumpOutMark, GenNop() );
	} else {
		// No "ifNil:" branch

		ObjectPtr oteSelector = AddSymbolToFrame( u8"ifNotNil:", messageRange, LiteralType::ReferenceOnly );

		if( !hasArg ) {
			// Since we've removed the Dup if the ifNotNil: block had no args, we need to ensure there is nil atop the stack
			// This should normally get optimized away later if the expression value is not used.

			// Generate the jump out instruction
			ip_t jumpOutMark = GenJumpInstruction( OpCode::LongJump );

			ifNilMark = GenInstruction( OpCode::ShortPushNil );

			SetJumpTarget( jumpOutMark, GenNop() );
		} else {
			ifNilMark = GenNop();
		}
	}

	SetJumpTarget( popAndJumpMark, ifNilMark );

	return true;
}

// Inline an optimized block that was only detected after it had been generated
// (e.g. a #repeat block). With closures this is easy - all we need to do is
// translate any far returns to method returns
void Compiler::InlineOptimizedBlock( ip_t nStart, ip_t nStop )
{
	ip_t i = nStart;
	while( i < nStop ) {
		Bytecode& bytecode = m_bytecodes[ i ];
		size_t len = bytecode.InstructionLength();

		switch( bytecode.Opcode() ) {
		case OpCode::BlockCopy:
			// We must skip any nested blocks
			_ASSERTE( bytecode.m_target > i + len );
			i = bytecode.m_target;
			_ASSERTE( m_bytecodes[ i - 1 ].IsReturn() );
			break;

		case OpCode::FarReturn:
			if( !IsInBlock() )
				bytecode.SetOpcode( OpCode::ReturnMessageStackTop );
			// Drop through

		default:
			i += len;
			break;
		};
	}
}

LoopReceiverType Compiler::InlineLoopBlock( const ip_t loopmark, const TextRange& tokenRange )
{
	const ip_t nPrior = m_codePointer - 2;
	const Bytecode& prior = m_bytecodes[ nPrior ]; // Nop following this instruction
	if( !prior.IsOpCode() || prior.Opcode() != OpCode::ReturnBlockStackTop || m_bytecodes[ loopmark + 1 ].Opcode() != OpCode::BlockCopy ) {
		// Receiver is not a literal block so do not use optimized loop block form
		return LoopReceiverType::Other;
	}

	// We have a block on the stack, remove its wrapper to leave
	// only the contained code, but first check that it is a niladic block
	Bytecode& loopHead = m_bytecodes[ loopmark ];
	if( loopHead.m_pScope->ArgumentCount() != 0 ) {
		// Receiver is not a niladic block so do not use optimized loop block form
		return LoopReceiverType::NonNiladicBlock;
	}

	if( loopHead.m_pScope->IsEmptyBlock() )
		return LoopReceiverType::EmptyBlock;

	_ASSERTE( loopHead.Opcode() == OpCode::Nop );
	ip_t firstInBlock = loopmark + 1 + BlockCopyInstructionSize;
	InlineOptimizedBlock( firstInBlock, nPrior );

	// Mark the scope as being optimized
	_ASSERTE( loopHead.Opcode() == OpCode::Nop );
	loopHead.m_pScope->BeOptimizedBlock();

	UngenInstruction( loopmark + 1 ); // BlockCopy (multi-byte instruction)
	_ASSERTE( nPrior == m_codePointer - 2 );
	_ASSERTE( prior.Opcode() == OpCode::ReturnBlockStackTop );
	VERIFY( RemoveTextMapEntry( nPrior ) );
	UngenInstruction( nPrior ); // Return block stack top
	// If a debug method, also Nop out the breakpoint before the return instruction
	if( WantDebugMethod() ) {
		_ASSERTE( m_bytecodes[ nPrior - 1 ].Opcode() == OpCode::Break );
		UngenInstruction( nPrior - 1 );
	}

	return LoopReceiverType::NiladicBlock;
}

bool Compiler::ParseRepeatLoop( const ip_t loopmark, const TextRange& receiverRange )
{
	// We add a literal symbol to the frame for the message send regardless of
	// whether we are able to generate the inlined version so that searching
	// for references, etc, works as expected.
	ObjectPtr oteSelector = AddSymbolToFrame( ThisTokenText(), ThisTokenRange(), LiteralType::ReferenceOnly );

	switch( InlineLoopBlock( loopmark, ThisTokenRange() ) ) {
	case LoopReceiverType::NonNiladicBlock:
	case LoopReceiverType::Other:
		Warning( receiverRange, ParseWarning::ExpectNiladicBlockReceiver, ToOop( oteSelector ) );
		return false;
	}

	// Throw away the result of the block evaluation
	GenPopStack();

	// #repeat is very simple we just unconditionally jump back to the start again
	GenJump( OpCode::LongJump, loopmark );

	return true;
}

ObjectPtr Compiler::AddSymbolToFrame( LPUTF8 s, const TextRange& tokenRange, LiteralType type )
{
	ObjectPtr oteSelector = InternSymbol( s );
	AddToFrame( ToOop( oteSelector ), tokenRange, type );
	return oteSelector;
}

// Return whether we it was suitable to optimize this loop block
template <bool WhileTrue>
bool Compiler::ParseWhileLoopBlock(
	const ip_t loopmark,
	const TextRange& tokenRange,
	const TextRange& receiverRange )
{
	ObjectPtr oteSelector = AddSymbolToFrame( WhileTrue ? u8"whileTrue:" : u8"whileFalse:", tokenRange, LiteralType::ReferenceOnly );

	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectNiladicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	switch( InlineLoopBlock( loopmark, tokenRange ) ) {
	case LoopReceiverType::NonNiladicBlock:
	case LoopReceiverType::Other:
		Warning( receiverRange, ParseWarning::ExpectNiladicBlockReceiver, ToOop( oteSelector ) );
		return false;

	case LoopReceiverType::EmptyBlock:
		CompileError( receiverRange, ParseError::EmptyConditionBlock, ToOop( oteSelector ) );
		return false;
	}

	// We've generated (and inlined) the loop condition block already
	// Now we need to insert conditional jump over the loop body block which should
	// be taken if the condition is false if a while true loop, or true if a while
	// false loop (since it is the jump out)

	// To have a breakpoint on the loop condition check uncomment the breakpoint and the text map lines marked with *1*
	// BreakPoint(); // *1*
	const OpCode popAndJumpInstruction = WhileTrue ? OpCode::LongJumpIfFalse : OpCode::LongJumpIfTrue;
	ip_t condJumpMark = GenJumpInstruction( popAndJumpInstruction );
	// We need a text map entry for the loop jump in case a mustBeBoolean error gets raised here
	size_t nLoopTextMap = AddTextMap( condJumpMark, tokenRange ); // *1* textStart, LastTokenRange.m_stop);

	// Parse the loop body
	{
		PushOptimizedScope();

		// Parse the loop body ...
		ParseOptimizeBlock( 0 );

		PopOptimizedScope( ThisTokenRange().m_stop );

		//... and ignore its result
		GenPopStack();
		NextToken();
	}

	// Unconditionally jump back to the loop condition
	ip_t jumpPos = GenJump( OpCode::LongJump, loopmark );

	// if (WantTextMap()) m_textMaps[nLoopTextMap].m_stop = LastTokenRange.m_stop;	// *1*

	// Return Nil
	ip_t exitMark = GenInstruction( OpCode::ShortPushNil );

	// We can now set the target of the forward conditional jump
	SetJumpTarget( condJumpMark, exitMark );

	return true;
}

// Returns whether we were able to optimize this loop
template <bool WhileTrue>
bool Compiler::ParseWhileLoop( const ip_t loopmark, const TextRange& receiverRange )
{
	ObjectPtr oteSelector = AddSymbolToFrame( ThisTokenText(), ThisTokenRange(), LiteralType::ReferenceOnly );

	switch( InlineLoopBlock( loopmark, ThisTokenRange() ) ) {
	case LoopReceiverType::NonNiladicBlock:
	case LoopReceiverType::Other:
		Warning( receiverRange, ParseWarning::ExpectNiladicBlockReceiver, ToOop( oteSelector ) );
		return false;

	case LoopReceiverType::EmptyBlock:
		CompileError( receiverRange, ParseError::EmptyConditionBlock, ToOop( oteSelector ) );
		return false;
	}

	// #whileTrue/#whileFalse is very simple to inline - we only need one conditional jump at the end
	// after the condition block

	ip_t jumpPos = GenJump( WhileTrue ? OpCode::LongJumpIfTrue : OpCode::LongJumpIfFalse, loopmark );
	AddTextMap( jumpPos, ThisTokenRange() );

	// Result of a #whileTrue/#whileFalse should be nil
	GenInstruction( OpCode::ShortPushNil );

	return true;
}

TempVarRef* Compiler::AddOptimizedTemp( const std::u8string& tempName, const TextRange& range )
{
	_ASSERTE( m_pCurrentScope->IsOptimizedBlock() );
	TempVarDecl* pDecl = AddTemporary( tempName, range, false );
	pDecl->BeReadOnly();
	return m_pCurrentScope->AddTempRef( pDecl, VarRefType::Write, range );
}

void Compiler::ParseToByNumberDo( ip_t toPointer, Oop oopNumber, bool bNegativeStep )
{
	PushOptimizedScope();

	// Add an "each". This should be at the top of the temporary stack as it is taken over by the do: block
	TempVarRef* pEachTempRef = AddOptimizedTemp( eachTempName );

	// Start to generate bytecodes

	// First we must store that from value into our 'each' counter variable/argument. This involves
	// stepping back a bit ...
	_ASSERTE( toPointer < m_codePointer );
	ip_t currentPos = m_codePointer;
	m_codePointer = toPointer;
	// Note we store so leaving the value on the stack as the result of the whole expression
	GenStoreTemp( pEachTempRef );
	m_codePointer = currentPos + m_bytecodes[ toPointer ].InstructionLength();

	// Dup the to: value
	GenDup();
	// And push the from value
	GenPushTemp( pEachTempRef );

	// We must jump over the block to the test first time through
	ip_t jumpOver = GenJumpInstruction( OpCode::LongJump );

	ip_t loopHead = m_codePointer;

	// Parse the one argument block.
	// Leave nothing on the stack, expect 1 argument
	ParseOptimizeBlock( 1 );

	// Pop off the result of the optimized block
	GenPopStack();

	GenDup();
	GenPushTemp( pEachTempRef );
	// If the step is 1/-1, this will be optimised down to Increment/Decrement
	GenNumber( oopNumber, LastTokenRange() );
	ip_t add = GenInstruction( OpCode::SendArithmeticAdd );
	ip_t store = GenStoreTemp( pEachTempRef );

	ip_t comparePointer = m_codePointer;

	if( bNegativeStep )
		GenInstruction( OpCode::SendArithmeticGt );
	else
		// Note that < is the best message to send, since it is normally directly implemented
		GenInstruction( OpCode::SendArithmeticLt );

	GenJump( OpCode::LongJumpIfFalse, loopHead );

	// Pop the to: value
	GenPopStack();

	SetJumpTarget( jumpOver, comparePointer );

	// TODO: Is this in the right place? What is the last real IP of the loop
	PopOptimizedScope( ThisTokenRange().m_stop );
	NextToken();
}

// produce optimized form of to:do: message
bool Compiler::ParseToDoBlock( textpos_t exprStart, ip_t toPointer )
{
	ObjectPtr oteSelector = AddSymbolToFrame( u8"to:do:", TextRange( exprStart, exprStart + 2 ), LiteralType::ReferenceOnly );

	// Only optimize if a block is next
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectMonadicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	ParseToByNumberDo( toPointer, IntegerObjectOf( 1 ), false );
	return true;
}

// Produce optimized form of to:by:do: message
bool Compiler::ParseToByDoBlock( textpos_t exprStart, ip_t toPointer, ip_t byPointer )
{
	_ASSERTE( toPointer > ip_t::zero && byPointer > ip_t::zero );

	ObjectPtr oteSelector = AddSymbolToFrame( u8"to:by:do:", TextRange( exprStart, exprStart + 2 ), LiteralType::ReferenceOnly );

	// Only optimize if a block is next
	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( ParseWarning::ExpectMonadicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	Oop oopStep = LastIsPushNumber();
	if( oopStep != NULL ) {
		GenPopStack(); // Pop off the "by" argument

		bool bNegativeStep;
		if( IsIntegerObject( oopStep ) )
			bNegativeStep = IntegerValueOf( oopStep ) < 0;
		else {
			ObjectPtr stepClass = VmApi::FetchClassOf( oopStep );
			if( stepClass == WellKnownObject( WellKnown::ClassFloat ) ) {
				double* pfValue = reinterpret_cast<double*>( FetchBytesOf( FromOop<ObjectPtr>( oopStep ) ) );
				bNegativeStep = *pfValue < 0;
			} else {
				// Have to call into Smalltalk to find out if it is negative
				Oop oopIsNegative = VmApi::Perform( oopStep, WellKnownObject( WellKnown::negativeSymbol ) );
				bNegativeStep = oopIsNegative == ToOop( WellKnownObject( WellKnown::True ) );
			}
		}

		ParseToByNumberDo( toPointer, oopStep, bNegativeStep );
		return true;
	}

	return false;
}

// Produce optimized form of timesRepeat: [...].
// Returns true if optimization performed.
// Note that we perform the conditional jump as a backwards jump at the end for optimal performance
bool Compiler::ParseTimesRepeatLoop( const TextRange& messageRange, const textpos_t textPosition )
{
	ObjectPtr oteSelector = AddSymbolToFrame( u8"timesRepeat:", messageRange, LiteralType::ReferenceOnly );

	if( !ThisTokenIsBinary( '[' ) ) {
		Warning( messageRange, ParseWarning::ExpectNiladicBlockArg, ToOop( oteSelector ) );
		return false;
	}

	// Can apply extra optimizations if receiver is known SmallInteger
	intptr_t loopTimes = 0;
	bool isIntReceiver = LastIsPushSmallInteger( loopTimes );

	ip_t startMark = GenDup();

	ip_t jumpOver = GenJumpInstruction( OpCode::LongJump );
	ip_t loopHead = m_codePointer;

	PushOptimizedScope();

	// Parse the loop block and ignore its result
	ParseOptimizeBlock( 0 );
	GenPopStack();
	PopOptimizedScope( ThisTokenRange().m_stop );
	NextToken();

	if( isIntReceiver && loopTimes <= 0 ) {
		// Blank out all our bytecodes if we have 0 or less loops
		const ip_t loopEnd = m_codePointer;
		for( ip_t p = startMark; p < loopEnd; p++ )
			UngenInstruction( p );

		return true;
	}

	// Decrement counter
	GenInstruction( OpCode::DecrementStackTop );

	// Dup counter for compare
	ip_t testMark = GenDup();

	// Fill in forward unconditional jump before the head of the loop
	// which jumps to the conditional test
	SetJumpTarget( jumpOver, testMark );

	if( isIntReceiver ) {
		// Using IsZero speeds up empty loop by about 5%.
		_ASSERTE( loopTimes > 0 );
		GenInstruction( OpCode::IsZero );
	} else {
		// Test for another run around the wheel - favour use of #<, therefore need to test against 1 rather than 0
		GenInteger( 1, TextRange() );

		// No breakpoint wanted here
		// GenMessage("<", 1);
		GenInstruction( OpCode::SendArithmeticLt );
	}

	// Conditional jump back to loop head
	GenJump( OpCode::LongJumpIfFalse, loopHead );

	// Pop off the loop counter, leaving the integer receiver on the stack
	GenPopStack();

	return true;
}

// Parse the loop block and ignore its result
void Compiler::ParseOptimizeBlock( argcount_t arguments )
{
	if( !ThisTokenIsBinary( '[' ) ) {
		CompileError( ParseError::ExpectLiteralBlock );
		return;
	}

	textpos_t nTextStart = ThisTokenRange().m_start;

	_ASSERTE( IsInOptimizedBlock() );

	// Parse the arguments - note we parse them anyway, regardless of whether they are wanted,
	// and subsequently complain if there are too many
	NextToken();
	argcount_t argument = 0;
	while( m_ok && ThisTokenIsSpecial( ':' ) ) {
		if( NextToken() == LexToken::NameConst ) {
			if( argument < arguments )
				RenameTemporary( argument, ThisTokenText(), ThisTokenRange() );
			else
				AddTemporary( ThisTokenText(), ThisTokenRange(), true );
			argument++;
			NextToken();
		} else
			CompileError( ParseError::ExpectVariable );
	}

	textpos_t argBar = textpos_t::npos;
	if( m_ok && argument > 0 ) {
		if( ThisTokenIsBinary( TEMPS_DELIMITER ) ) {
			argBar = ThisTokenRange().m_stop;
			NextToken();
		} else {
			CompileError( TextRange( nTextStart, LastTokenRange().m_stop ), ParseError::BlockArgListNotClosed );
		}
	}

	if( m_ok ) {
		// Temporarily commented out for interim release
		ParseTemporaries();

		ParseBlockStatements();
		if( m_ok && ThisToken() != LexToken::CloseSquare )
			CompileError( TextRange( nTextStart, LastTokenRange().m_stop ), ParseError::BlockNotClosed );
	}

	if( m_ok && argument != arguments )
		CompileError( TextRange( nTextStart, argBar < textpos_t::start ? ThisTokenRange().m_stop : argBar ), ParseError::IncorrectBlockArgCount );
}
