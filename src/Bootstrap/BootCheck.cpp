// BootCheck.cpp: the mode -bootcheck of Dolphin.exe (BootCheck.h)
//
// For each package it writes a line of fields separated by tabs: P, the
// name, the number of classes, of their methods, of loose methods, of globals,
// of binary globals, of global aliases and of scripts, and the name of the
// boot class as a symbol, or nil. Each error follows on a line that starts
// with E.

#include "pch.h"
#include "Ist.h"
#include "BootCheck.h"
#include "Bootstrap.h"
#include "ProductReader.h"

int BootCheck::Run( const ProductSources& sources )
{
	ReadErrors errors;
	ProductDescription product;
	ProductReader reader( Bootstrap::InstallationFolder(), sources, errors );
	reader.Read( product );

	std::ostringstream out;
	for( const auto& package : product.packages ) {
		out
			<< "P\t" << package.name << '\t' << package.classes.size() << '\t' << package.methods.size() << '\t' << package.body.methods.size()
			<< '\t' << package.globalNames.size() << '\t' << package.binaryGlobalNames.size() << '\t' << package.globalAliasNames.size() << '\t'
			<< package.scripts.size() << '\t' << ( package.bootClassName.empty() ? "nil" : "#" + package.bootClassName ) << "\r\n";
	}
	for( const auto& message : errors.Messages() )
		out << "E\t" << message << "\r\n";
	out << errors.Count() << " errors in " << product.packages.size() << " packages\r\n";
	Bootstrap::Write( out.str() );
	return static_cast<int>( std::min<size_t>( errors.Count(), INT_MAX ) );
}

