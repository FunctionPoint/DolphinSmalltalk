#pragma once

// ProductDescription.h: the packages of the product, as ProductReader reads them
// from the sources

#include "PackageDescription.h"

#include <vector>

struct ProductDescription
{
	// In the order in which they load: that of Smalltalk\Product.txt, which
	// starts with the base package, but each after its prerequisites
	std::vector<PackageDescription> packages;
};
