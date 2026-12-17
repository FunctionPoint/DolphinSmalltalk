#pragma once

/******************************************************************************

	File: StClassDescription.h

	Description:

	VM representation of Smalltalk ClassDescription class and subclasses.
	This level of specialization is not used by the VM, which works at the
	Behavior level only

******************************************************************************/

#include "StBehavior.h"

namespace St {
class ClassDescription : public Behavior
{
public:
	OteRef<ArrayOte> m_instanceVariables;
	OteRef<Ote> m_methodsCatalogue;
	OteRef<Ote> m_protocols;

	static constexpr size_t InstanceVariablesIndex = Behavior::FixedSize;
	static constexpr size_t MethodsCatalogueIndex = InstanceVariablesIndex + 1;
	static constexpr size_t ProtocolsIndex = MethodsCatalogueIndex + 1;
	static constexpr size_t FixedSize = ProtocolsIndex + 1;
};

class Class : public ClassDescription
{
public:
	// TODO: Use Utf8String
	OteRef<AnsiStringOte> m_name;
	OteRef<Ote> m_classPool; /* dictionary of varName, storage */
	OteRef<Ote> m_sharedPools;
	OteRef<Ote> m_comment;
	OteRef<Ote> m_classCategories;
	OteRef<Ote> m_guid;

	static constexpr size_t NameIndex = ClassDescription::FixedSize;
	static constexpr size_t ClassPoolIndex = NameIndex + 1;
	static constexpr size_t SharedPoolsIndex = ClassPoolIndex + 1;
	static constexpr size_t CommentIndex = SharedPoolsIndex + 1;
	static constexpr size_t ClassCategoriesIndex = CommentIndex + 1;
	static constexpr size_t GuidIndex = ClassCategoriesIndex + 1;
	static constexpr size_t FixedSize = GuidIndex + 1;

#ifdef _DEBUG
	LPCSTR Name() const;
#endif
};

class MetaClass : public ClassDescription
{
public:
	OteRef<ClassOte> m_instanceClass;

	static constexpr size_t InstanceClassIndex = ClassDescription::FixedSize;
	static constexpr size_t FixedSize = InstanceClassIndex + 1;
};

class StringClass : Class
{
public:
	StringEncoding Encoding() const;
};
} // namespace St
