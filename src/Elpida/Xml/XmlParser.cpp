/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

//
// Created by klapeto on 22/11/2023.
//

#include "Elpida/Xml/XmlParser.hpp"

#include "Elpida/Xml/CharacterStream.hpp"
#include "Elpida/Xml/XmlElement.hpp"
#include "Elpida/Xml/ParseException.hpp"
#include "Elpida/Xml/StringBuffer.hpp"

#include <sstream>
#include <string>
#include <vector>

namespace Elpida
{
	enum class NextNode
	{
		Element,
		Content,
		Cdata
	};

	static NextNode SkipUnusableAndGetNextNodeType(CharacterStream& stream)
	{
		while (!stream.Eof())
		{
			stream.SkipSpace();
			auto c = stream.Current();
			if (c == '<')
			{
				if (stream.Next())
				{
					c = stream.Current();
					if (c == '?')
					{
						if (!stream.SkipUntilString("?>"))
						{
							throw ParseException("Eof", "'?>'");
						}
					}
					else if (c == '!')
					{
						if (!stream.Next())
						{
							throw ParseException("Eof", " '-' or '[CDATA['");
						}
						if (stream.Current() == '-')
						{
							if (!stream.Next())
							{
								throw ParseException("Unexpected end of file: expected '-'");
							}

							if (stream.Current() != '-')
							{
								throw ParseException("Unexpected character: expected '-'");
							}

							if (!stream.SkipUntilString("-->"))
							{
								throw ParseException("Unexpected end of file: expected '-->'");
							}
						}
						else if (stream.Current() == '[')
						{
							if (!stream.ConsumeNextChars("[CDATA["))
							{
								throw ParseException("Unexpected character: expected '[CDATA['");
							}
							stream.Next();
							return NextNode::Cdata;
						}
						else if (stream.Current() == 'D')
						{
							if (!stream.ConsumeNextChars("DOCTYPE"))
							{
								throw ParseException("Unexpected character: expected 'DOCTYPE'");
							}
							if (!stream.SkipUntilString(">"))
							{
								throw ParseException("Unexpected end of file: expected '>'");
							}
						}
						else {
							throw ParseException("Unexpected character: expected '-' or '[CDATA[' or 'DOCTYPE'");
						}
					}
					else
					{
						return NextNode::Element;
					}
				}
				else
				{
					throw ParseException("Unexpected end of file: ended with <");
				}
			}
			else if (c == '>')
			{
				stream.Next();
				continue;
			}
			else
			{
				return NextNode::Content;
			}
			// A skipped <?...?>, <!--...--> or <!DOCTYPE ...> leaves the stream after its '>': no Next() here, it would
			// drop the first character of what follows (a following '<' broke the next tag)
		}
		return NextNode::Content;
	}

	static XmlMap ParseAttributes(CharacterStream& stream, bool& inlineElement)
	{
		XmlMap returnAttributes;

		while (!stream.Eof())
		{
			stream.SkipSpace();
			if (stream.Current() == '/')
			{
				if (!stream.Next())
				{
					throw ParseException("Unexpected end of file. Expected />");
				}
				if (stream.Current() == '>')
				{
					inlineElement = true;
					break;
				}

				throw ParseException("Unexpected end of file. Expected '>' after '/'");
			}
			if (stream.Current() == '>')
			{
				inlineElement = false;
				break;
			}

			auto name = stream.GetStringViewWhile([](auto c) { return !CharacterStream::IsSpace(c) && c != '='; });

			stream.Skip([](auto c) { return CharacterStream::IsSpace(c) || c == '='; });

			auto quote = stream.Current();
			if (quote != '\"' && quote != '\'')
			{
				throw ParseException(std::string("Unexpected character after = (") + quote + "). Expected quote ' or \"");
			}

			if (!stream.Next())
			{
				throw ParseException("Unexpected end of file. Expected attribute='value'");
			}

			auto value = stream.GetStringViewWhile([quote](auto c) { return c != quote; });

			returnAttributes.Set(name, std::string(value));
			stream.Next();
		}

		if (stream.Current() != '>')
		{
			throw ParseException("Unexpected character. Expected end of element '>");
		}

		return returnAttributes;
	}

	static std::string ParseName(CharacterStream& stream)
	{
		if (CharacterStream::IsSpace(stream.Current()))
		{
			throw ParseException("Unexpected space after '<'");
		}
		return std::string(stream.GetStringViewWhile([](auto c)
		{
			// '/' ends the name of a self-closing element without a space before it (<name/>)
			return !CharacterStream::IsSpace(c) && c != '>' && c != '/';
		}));
	}

	static XmlElement ParseElement(CharacterStream& stream)
	{
		constexpr std::size_t BUFFER_SIZE = 256;
		if (stream.Eof())
		{
			throw ParseException("Unexpected end of file. Expected <element>");
		}
		auto name = ParseName(stream);

		if (name.empty())
		{
			throw ParseException("Unexpected empty name of element. Expected <element>");
		}
		bool inlineElement;
		auto attributes = ParseAttributes(stream, inlineElement);

		if (inlineElement)
		{
			return {std::move(name), std::move(attributes), {}, {}};
		}

		std::vector<XmlElement> children;

		while (!stream.Eof())
		{
			if (auto type = SkipUnusableAndGetNextNodeType(stream); type == NextNode::Element)
			{
				if (stream.Current() == '/')
				{
					stream.Next();
					if (stream.GetStringViewWhile([](auto c) { return c != '>'; }) != name)
					{
						throw ParseException("Unexpected end of element name");
					}
					return {std::move(name), std::move(attributes), {}, std::move(children)};
				}
				children.push_back(ParseElement(stream));
			}
			else if (type == NextNode::Cdata)
			{
				StringBuffer<BUFFER_SIZE> buffer;
				bool spaceNeeded = false;
				stream.SkipSpace();
				while (!stream.Eof())
				{
					if (const auto c = stream.Current(); c == ']')
					{
						if (stream.ConsumeNextCharsCond("]]>"))
						{
							break;
						}
					}
					else if (CharacterStream::IsSpace(c))
					{
						spaceNeeded = true;
					}
					else
					{
						if (spaceNeeded)
						{
							buffer.Append(' ');
							spaceNeeded = false;
						}
						buffer.Append(c);
					}
					stream.Next();
				}
				children.push_back(XmlElement("", {}, std::move(buffer.GetString()), {}));
			}
			else
			{
				StringBuffer<BUFFER_SIZE> buffer;
				bool spaceNeeded = false;
				stream.SkipSpace();
				while (!stream.Eof())
				{
					if (const auto c = stream.Current(); c == '<')
					{
						break;
					}
					else if (CharacterStream::IsSpace(c))
					{
						spaceNeeded = true;
					}
					else
					{
						if (spaceNeeded)
						{
							buffer.Append(' ');
							spaceNeeded = false;
						}
						buffer.Append(c);
					}
					stream.Next();
				}

				children.push_back(XmlElement("", {}, std::move(buffer.GetString()), {}));
			}
		}

		throw ParseException("Unexpected end of element name");
	}

	XmlElement XmlParser::Parse(const char* data, const std::size_t size)
	{
		CharacterStream stream(data, size);

		if (SkipUnusableAndGetNextNodeType(stream) != NextNode::Element)
		{
			throw ParseException("Unexpected end of file: expected at least one <element>");
		}
		return ParseElement(stream);
	}
} // Elpida
