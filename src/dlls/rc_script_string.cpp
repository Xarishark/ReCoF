// ReCoF campaign scripts (B593): the string type, on std::string. Written for ReCoF rather than AngelScript's own add-on
// so that every string counts in the scripts' memory and none grows past RC_STRING_MAX characters.
#include <string>
#include <map>
#include <set>
#include <vector>
#include <new>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#define RC_SCRIPT_INTERNAL
#include "rc_script.h"
#include "../external/angelscript/add_on/scriptarray/scriptarray.h"

//-----------------------------------------------------------------------------
// the literals in the scripts' source, each once
//-----------------------------------------------------------------------------
class RcStringFactory : public asIStringFactory
{
public:
	std::map<std::string, std::pair<RcString *, int> > m_All;
	std::map<const void *, std::string> m_Back;

	const void *GetStringConstant( const char *data, asUINT length )
	{
		std::string key( data, length );
		std::map<std::string, std::pair<RcString *, int> >::iterator it = m_All.find( key );
		if ( it == m_All.end() )
		{
			RcString *p = new RcString( data, length );
			it = m_All.insert( std::make_pair( key, std::make_pair( p, 0 ) ) ).first;
			m_Back[p] = key;
		}
		it->second.second++;
		return it->second.first;
	}

	int ReleaseStringConstant( const void *str )
	{
		std::map<const void *, std::string>::iterator b = m_Back.find( str );
		if ( b == m_Back.end() )
			return asERROR;
		std::map<std::string, std::pair<RcString *, int> >::iterator it = m_All.find( b->second );
		if ( it != m_All.end() && --it->second.second == 0 )
		{
			delete it->second.first;
			m_All.erase( it );
			m_Back.erase( b );
		}
		return asSUCCESS;
	}

	int GetRawStringData( const void *str, char *data, asUINT *length ) const
	{
		const RcString *s = (const RcString *)str;
		if ( !s )
			return asERROR;
		if ( length )
			*length = (asUINT)s->length();
		if ( data )
			memcpy( data, s->c_str(), s->length() );
		return asSUCCESS;
	}
};
static RcStringFactory s_Factory;

static RcString &Fit( RcString &s )
{
	if ( s.length() > RC_STRING_MAX )
	{
		s.resize( RC_STRING_MAX );
		RcThrow( "a string is longer than %d characters", RC_STRING_MAX );
	}
	return s;
}

static void Construct( RcString *p ) { new ( p ) RcString(); }
static void ConstructCopy( const RcString &o, RcString *p ) { new ( p ) RcString( o ); }
static void Destruct( RcString *p ) { p->~RcString(); }
static RcString &Assign( const RcString &o, RcString &s ) { s = o; return s; }

static RcString FromInt( asINT64 v )
{
	char sz[32];
	sprintf( sz, "%lld", (long long)v );
	return RcString( sz );
}
static RcString FromDouble( double v )
{
	char sz[64];
	sprintf( sz, "%g", v );
	return RcString( sz );
}

static RcString &AddTo( const RcString &o, RcString &s ) { s += o; return Fit( s ); }
static RcString &AddToInt( asINT64 v, RcString &s ) { s += FromInt( v ); return Fit( s ); }
static RcString &AddToDouble( double v, RcString &s ) { s += FromDouble( v ); return Fit( s ); }
static RcString &AddToBool( bool v, RcString &s ) { s += v ? "true" : "false"; return Fit( s ); }
static RcString Add( const RcString &a, const RcString &b ) { RcString s = a; s += b; Fit( s ); return s; }
static RcString AddInt( const RcString &a, asINT64 v ) { return Add( a, FromInt( v ) ); }
static RcString AddDouble( const RcString &a, double v ) { return Add( a, FromDouble( v ) ); }
static RcString AddBool( const RcString &a, bool v ) { return Add( a, v ? "true" : "false" ); }
static RcString IntAdd( asINT64 v, const RcString &a ) { return Add( FromInt( v ), a ); }
static RcString DoubleAdd( double v, const RcString &a ) { return Add( FromDouble( v ), a ); }
static RcString BoolAdd( bool v, const RcString &a ) { return Add( v ? "true" : "false", a ); }

static bool Equals( const RcString &a, const RcString &b ) { return a == b; }
static int Cmp( const RcString &a, const RcString &b ) { return a < b ? -1 : a == b ? 0 : 1; }
static asUINT Length( const RcString &s ) { return (asUINT)s.length(); }
static bool IsEmpty( const RcString &s ) { return s.empty(); }

static asBYTE At( const RcString &s, asUINT i )
{
	if ( i < s.length() )
		return (asBYTE)s[i];
	RcThrow( "character %u of a string of %u", i, (asUINT)s.length() );
	return 0;
}

static RcString Substr( const RcString &s, asUINT start, int count )
{
	if ( start >= s.length() || count == 0 )
		return RcString();
	return s.substr( start, count < 0 ? RcString::npos : (size_t)count );
}

static int FindFirst( const RcString &s, const RcString &what, asUINT start )
{
	size_t i = start > s.length() ? RcString::npos : s.find( what, start );
	return i == RcString::npos ? -1 : (int)i;
}

static int FindLast( const RcString &s, const RcString &what )
{
	size_t i = s.rfind( what );
	return i == RcString::npos ? -1 : (int)i;
}

static RcString Replace( const RcString &s, const RcString &from, const RcString &to )
{
	RcString out;
	size_t at = 0;
	while ( !from.empty() )
	{
		size_t i = s.find( from, at );
		if ( i == RcString::npos || out.length() > RC_STRING_MAX )
			break;
		out.append( s, at, i - at );
		out += to;
		at = i + from.length();
	}
	out.append( s, at, RcString::npos );
	Fit( out );
	return out;
}

static RcString Lower( const RcString &s )
{
	RcString o = s;
	for ( size_t i = 0; i < o.length(); i++ )
		o[i] = (char)tolower( (unsigned char)o[i] );
	return o;
}

static RcString Upper( const RcString &s )
{
	RcString o = s;
	for ( size_t i = 0; i < o.length(); i++ )
		o[i] = (char)toupper( (unsigned char)o[i] );
	return o;
}

static CScriptArray *Split( const RcString &s, const RcString &by )
{
	asIScriptContext *ctx = asGetActiveContext();
	if ( !ctx )
		return NULL;
	CScriptArray *pOut = CScriptArray::Create( ctx->GetEngine()->GetTypeInfoByDecl( "array<string>" ) );
	if ( !pOut )
		return NULL;
	size_t at = 0;
	while ( !by.empty() )
	{
		size_t i = s.find( by, at );
		if ( i == RcString::npos )
			break;
		RcString part = s.substr( at, i - at );
		pOut->InsertLast( &part );
		at = i + by.length();
	}
	RcString rest = s.substr( at );
	pOut->InsertLast( &rest );
	return pOut;
}

static RcString Join( const CScriptArray &a, const RcString &by )
{
	RcString out;
	for ( asUINT i = 0; i < a.GetSize(); i++ )
	{
		if ( i )
			out += by;
		out += *(const RcString *)a.At( i );
		if ( out.length() > RC_STRING_MAX )
			break;
	}
	Fit( out );
	return out;
}

static int ParseInt( const RcString &s ) { return atoi( s.c_str() ); }
static float ParseFloat( const RcString &s ) { return (float)atof( s.c_str() ); }

static RcString FormatFloat( double v, int decimals )
{
	char sz[400];
	if ( decimals < 0 )
		decimals = 0;
	if ( decimals > 10 )
		decimals = 10;
	_snprintf( sz, sizeof( sz ) - 1, "%.*f", decimals, v );
	sz[sizeof( sz ) - 1] = 0;
	return RcString( sz );
}

void RcScriptRegisterString( asIScriptEngine *e )
{
	RcCheck( e->RegisterObjectType( "string", sizeof( RcString ), asOBJ_VALUE | asGetTypeTraits<RcString>() ), "string" );
	RcCheck( e->RegisterStringFactory( "string", &s_Factory ), "string literals" );
	RcCheck( e->RegisterObjectBehaviour( "string", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION( Construct ), asCALL_CDECL_OBJLAST ), "string()" );
	RcCheck( e->RegisterObjectBehaviour( "string", asBEHAVE_CONSTRUCT, "void f(const string &in)", asFUNCTION( ConstructCopy ), asCALL_CDECL_OBJLAST ), "string(string)" );
	RcCheck( e->RegisterObjectBehaviour( "string", asBEHAVE_DESTRUCT, "void f()", asFUNCTION( Destruct ), asCALL_CDECL_OBJLAST ), "~string" );
	RcCheck( e->RegisterObjectMethod( "string", "string &opAssign(const string &in)", asFUNCTION( Assign ), asCALL_CDECL_OBJLAST ), "string =" );

#define OP_LAST( decl, fn )		RcCheck( e->RegisterObjectMethod( "string", decl, asFUNCTION( fn ), asCALL_CDECL_OBJLAST ), decl )
#define OP_FIRST( decl, fn )	RcCheck( e->RegisterObjectMethod( "string", decl, asFUNCTION( fn ), asCALL_CDECL_OBJFIRST ), decl )
	OP_LAST( "string &opAddAssign(const string &in)", AddTo );
	OP_LAST( "string &opAddAssign(int64)", AddToInt );
	OP_LAST( "string &opAddAssign(double)", AddToDouble );
	OP_LAST( "string &opAddAssign(bool)", AddToBool );
	OP_FIRST( "string opAdd(const string &in) const", Add );
	OP_FIRST( "string opAdd(int64) const", AddInt );
	OP_FIRST( "string opAdd(double) const", AddDouble );
	OP_FIRST( "string opAdd(bool) const", AddBool );
	OP_LAST( "string opAdd_r(int64) const", IntAdd );
	OP_LAST( "string opAdd_r(double) const", DoubleAdd );
	OP_LAST( "string opAdd_r(bool) const", BoolAdd );
	OP_FIRST( "bool opEquals(const string &in) const", Equals );
	OP_FIRST( "int opCmp(const string &in) const", Cmp );
	OP_FIRST( "uint8 opIndex(uint) const", At );

#define TEXT_M( decl, fn, doc )	OP_FIRST( decl, fn ); RcDocAdd( "Text", "string", "", decl, doc )
	TEXT_M( "uint length() const", Length, "How many characters it has." );
	TEXT_M( "bool isEmpty() const", IsEmpty, "True for \"\"." );
	TEXT_M( "string substr(uint start, int count = -1) const", Substr, "A part of it; count -1 is up to the end." );
	TEXT_M( "int findFirst(const string &in what, uint start = 0) const", FindFirst, "Where what begins, or -1." );
	TEXT_M( "int findLast(const string &in what) const", FindLast, "Where the last what begins, or -1." );
	TEXT_M( "string replace(const string &in from, const string &in to) const", Replace, "A copy with every from changed to to." );
	TEXT_M( "string toLower() const", Lower, "A copy in small letters." );
	TEXT_M( "string toUpper() const", Upper, "A copy in capitals." );
	TEXT_M( "array<string>@ split(const string &in by) const", Split, "The parts between each by: \"a,b\".split(\",\") has \"a\" and \"b\"." );

#define TEXT_G( decl, fn, doc )	RcCheck( e->RegisterGlobalFunction( decl, asFUNCTION( fn ), asCALL_CDECL ), decl ); RcDocAdd( "Text", "", "", decl, doc )
	TEXT_G( "string join(const array<string> &in parts, const string &in by)", Join, "The parts in one string, with by between them." );
	TEXT_G( "int parseInt(const string &in text)", ParseInt, "The whole number a text starts with, or 0." );
	TEXT_G( "float parseFloat(const string &in text)", ParseFloat, "The number a text starts with, or 0." );
	TEXT_G( "string formatFloat(double value, int decimals = 2)", FormatFloat, "A number as text, with that many decimals." );
}
