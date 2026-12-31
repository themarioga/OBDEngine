// OBJ_Loader.h - A Single Header OBJ Model Loader (Modified by Mario Gonzalez)

#pragma once

// Iostream - STD I/O Library
#include <iostream>

// Vector - STD Vector/Array Library
#include <vector>

// Unordered map - STD Hash Table Library
#include <unordered_map>

// Algorith - STD Operations
#include <algorithm>

// String - STD String Library
#include <string>

// fStream - STD File I/O Library
#include <fstream>

// Math.h - STD math Library
#include <math.h>

// Stdlib.h - strtof and strtol
#include <stdlib.h>

// Stdexcept - Base of the errors
#include <stdexcept>

// Print progress to console while loading (large models)
// #define OBJL_CONSOLE_OUTPUT

#ifndef NAMESPACE
	#define NAMESPACE objl
#endif

// Namespace: OBJL
//
// Description: The namespace that holds eveyrthing that
//	is needed and used for the OBJ Model Loader
namespace NAMESPACE
{
	// The file has something that cannot be read. The message says the file and the line
	class LoadError : public std::runtime_error
	{
	public:
		explicit LoadError(const std::string& message) : std::runtime_error(message) {}
	};

	// Structure: Vector2
	//
	// Description: A 2D Vector that Holds Positional Data
	struct Vector2
	{
		// Default Constructor
		Vector2()
		{
			X = 0.0f;
			Y = 0.0f;
		}
		// Variable Set Constructor
		Vector2(float X_, float Y_)
		{
			X = X_;
			Y = Y_;
		}
		// Bool Equals Operator Overload
		bool operator==(const Vector2& other) const
		{
			return (this->X == other.X && this->Y == other.Y);
		}
		// Bool Not Equals Operator Overload
		bool operator!=(const Vector2& other) const
		{
			return !(this->X == other.X && this->Y == other.Y);
		}
		// Addition Operator Overload
		Vector2 operator+(const Vector2& right) const
		{
			return Vector2(this->X + right.X, this->Y + right.Y);
		}
		// Subtraction Operator Overload
		Vector2 operator-(const Vector2& right) const
		{
			return Vector2(this->X - right.X, this->Y - right.Y);
		}
		// Float Multiplication Operator Overload
		Vector2 operator*(const float& other) const
		{
			return Vector2(this->X *other, this->Y * other);
		}

		// Positional Variables
		float X;
		float Y;
	};

	// Structure: Vector3
	//
	// Description: A 3D Vector that Holds Positional Data
	struct Vector3
	{
		// Default Constructor
		Vector3()
		{
			X = 0.0f;
			Y = 0.0f;
			Z = 0.0f;
		}
		// Variable Set Constructor
		Vector3(float X_, float Y_, float Z_)
		{
			X = X_;
			Y = Y_;
			Z = Z_;
		}
		// Bool Equals Operator Overload
		bool operator==(const Vector3& other) const
		{
			return (this->X == other.X && this->Y == other.Y && this->Z == other.Z);
		}
		// Bool Not Equals Operator Overload
		bool operator!=(const Vector3& other) const
		{
			return !(this->X == other.X && this->Y == other.Y && this->Z == other.Z);
		}
		// Addition Operator Overload
		Vector3 operator+(const Vector3& right) const
		{
			return Vector3(this->X + right.X, this->Y + right.Y, this->Z + right.Z);
		}
		// Subtraction Operator Overload
		Vector3 operator-(const Vector3& right) const
		{
			return Vector3(this->X - right.X, this->Y - right.Y, this->Z - right.Z);
		}
		// Float Multiplication Operator Overload
		Vector3 operator*(const float& other) const
		{
			return Vector3(this->X *other, this->Y * other, this->Z - other);
		}

		// Positional Variables
		float X;
		float Y;
		float Z;
	};

	// Structure: Vertex
	//
	// Description: Model Vertex object that holds
	//	a Position, Normal, and Texture Coordinate
	struct Vertex
	{
		// Position Vector
		Vector3 Position;

		// Normal Vector
		Vector3 Normal;

		// Texture Coordinate Vector
		Vector2 TextureCoordinate;
	};

	bool operator ==(const Vertex& a, const Vertex& b) {
		return (a.Position == b.Position && a.Normal == b.Normal && a.TextureCoordinate == b.TextureCoordinate);
	}

	// Structure: VertexHash
	//
	// Description: Hash consistent with the operator== of Vertex:
	//	std::hash gives the same value for 0.0 and -0.0
	struct VertexHash
	{
		size_t operator()(const Vertex& v) const
		{
			const float values[] = {
				v.Position.X, v.Position.Y, v.Position.Z,
				v.Normal.X, v.Normal.Y, v.Normal.Z,
				v.TextureCoordinate.X, v.TextureCoordinate.Y
			};
			size_t h = 0;
			for (float value : values)
				h ^= std::hash<float>()(value) + 0x9e3779b9 + (h << 6) + (h >> 2);
			return h;
		}
	};

	struct Material
	{
		Material()
		{
			// White and opaque, unless the file says something else
			Ka = Kd = Vector3(1.0f, 1.0f, 1.0f);
			Ns = 0.0f;
			Ni = 0.0f;
			d = 1.0f;
			illum = 0;
		}

		// Material Name
		std::string name;
		// Ambient Color
		Vector3 Ka;
		// Diffuse Color
		Vector3 Kd;
		// Specular Color
		Vector3 Ks;
		// Specular Exponent
		float Ns;
		// Optical Density
		float Ni;
		// Dissolve
		float d;
		// Illumination
		int illum;
		// Ambient Texture Map
		std::string map_Ka;
		// Diffuse Texture Map
		std::string map_Kd;
		// Specular Texture Map
		std::string map_Ks;
		// Specular Hightlight Map
		std::string map_Ns;
		// Alpha Texture Map
		std::string map_d;
		// Bump Map
		std::string map_bump;
	};

	// Structure: Mesh
	//
	// Description: A Simple Mesh Object that holds
	//	a name, a vertex list, and an index list
	struct Mesh
	{
		// Default Constructor
		Mesh()
		{

		}
		// Variable Set Constructor
		Mesh(std::vector<Vertex>& _Vertices, std::vector<unsigned int>& _Indices)
		{
			Vertices = _Vertices;
			Indices = _Indices;
		}
		// Mesh Name
		std::string MeshName;
		// Vertex List
		std::vector<Vertex> Vertices;
		// Index List
		std::vector<unsigned int> Indices;

		// Material
		Material MeshMaterial;
	};

	// Namespace: Math
	//
	// Description: The namespace that holds all of the math
	//	functions need for OBJL
	namespace math
	{
		// Vector3 Cross Product
		Vector3 CrossV3(const Vector3 a, const Vector3 b)
		{
			return Vector3(a.Y * b.Z - a.Z * b.Y,
				a.Z * b.X - a.X * b.Z,
				a.X * b.Y - a.Y * b.X);
		}

		// Vector3 Magnitude Calculation
		float MagnitudeV3(const Vector3 in)
		{
			return (sqrtf(powf(in.X, 2) + powf(in.Y, 2) + powf(in.Z, 2)));
		}

		// Vector3 DotProduct
		float DotV3(const Vector3 a, const Vector3 b)
		{
			return (a.X * b.X) + (a.Y * b.Y) + (a.Z * b.Z);
		}

		// Angle between 2 Vector3 Objects
		float AngleBetweenV3(const Vector3 a, const Vector3 b)
		{
			float angle = DotV3(a, b);
			angle /= (MagnitudeV3(a) * MagnitudeV3(b));
			return angle = acosf(angle);
		}
	}

	// Namespace: Algorithm
	//
	// Description: The namespace that holds all of the
	// Algorithms needed for OBJL
	namespace algorithm
	{
		// Vector3 Multiplication Opertor Overload
		Vector3 operator*(const float& left, const Vector3& right)
		{
			return Vector3(right.X * left, right.Y * left, right.Z * left);
		}

		// Check to see if a Vector3 Point is within a 3 Vector3 Triangle
		bool inTriangle(Vector3 point, Vector3 tri1, Vector3 tri2, Vector3 tri3)
		{
			// Starting vars
			Vector3 u = tri2 - tri1;
			Vector3 v = tri3 - tri1;
			Vector3 w = point - tri1;
			Vector3 n = math::CrossV3(u, v);

			float y = (math::DotV3(math::CrossV3(u, w), n) / math::DotV3(n, n));
			float b = (math::DotV3(math::CrossV3(u, w), n) / math::DotV3(n, n));
			float a = 1 - y - b;

			// Projected point
			//Vector3  p = (a * tri1) + (b * tri2) + (y * tri3);

			if (a >= 0 && a <= 1
				&& b >= 0 && b <= 1
				&& y >= 0 && y <= 1)
			{
				return true;
			}
			else
				return false;
		}

		// Split a String into a string array at a given token
		inline void split(const std::string &in,
			std::vector<std::string> &out,
			std::string token)
		{
			out.clear();

			std::string temp;

			for (int i = 0; i < int(in.size()); i++)
			{
				std::string test = in.substr(i, token.size());

				if (test == token)
				{
					if (!temp.empty())
					{
						out.push_back(temp);
						temp.clear();
						i += (int)token.size() - 1;
					}
					else
					{
						out.push_back("");
					}
				}
				else if (i + token.size() >= in.size())
				{
					temp += in.substr(i, token.size());
					out.push_back(temp);
					break;
				}
				else
				{
					temp += in[i];
				}
			}
		}

		// Get tail of string after first token and possibly following spaces
		inline std::string tail(const std::string &in)
		{
			size_t token_start = in.find_first_not_of(" \t");
			size_t space_start = in.find_first_of(" \t", token_start);
			size_t tail_start = in.find_first_not_of(" \t", space_start);
			size_t tail_end = in.find_last_not_of(" \t");
			if (tail_start != std::string::npos && tail_end != std::string::npos)
			{
				return in.substr(tail_start, tail_end - tail_start + 1);
			}
			else if (tail_start != std::string::npos)
			{
				return in.substr(tail_start);
			}
			return "";
		}

		// Get first token of string
		inline std::string firstToken(const std::string &in)
		{
			if (!in.empty())
			{
				size_t token_start = in.find_first_not_of(" \t");
				size_t token_end = in.find_first_of(" \t", token_start);
				if (token_start != std::string::npos && token_end != std::string::npos)
				{
					return in.substr(token_start, token_end - token_start);
				}
				else if (token_start != std::string::npos)
				{
					return in.substr(token_start);
				}
			}
			return "";
		}

		inline bool isBlank(char c)
		{
			return c == ' ' || c == '\t';
		}

		// If there is nothing else in the line
		inline bool isEnd(const char *&text)
		{
			while (isBlank(*text))
				text++;
			return *text == 0 || *text == '#';
		}

		// Read the next number of a line and go on to what follows. If it is not a number, return false
		inline bool readNumber(const char *&text, float &value)
		{
			if (isEnd(text))
				return false;
			char *end;
			const float number = strtof(text, &end);
			if (end == text || (*end != 0 && !isBlank(*end)))
				return false;
			value = number;
			text = end;
			return true;
		}

		// The same with the number of an element of a face, that counts from 1 or, if it is negative,
		// from the last one. It returns the position from 0, or -1 if it is not a number or there is no such element
		inline long readIndex(const char *&text, size_t amount)
		{
			char *end;
			// strtol skips the blanks
			if (isBlank(*text))
				return -1;
			long number = strtol(text, &end, 10);
			if (end == text)
				return -1;
			text = end;
			if (number < 0 && number >= -long(amount))
				return long(amount) + number;
			return number > 0 && number <= long(amount) ? number - 1 : -1;
		}

		// The next line, without the end of the ones written in Windows
		inline bool readLine(std::ifstream &file, std::string &line)
		{
			if (!std::getline(file, line))
				return false;
			if (!line.empty() && line.back() == '\r')
				line.pop_back();
			return true;
		}

		// The name of a file as this system understands it: without quotes around it, and with / between the folders
		inline std::string fileName(std::string name)
		{
			if (name.size() >= 2 && name.front() == '"' && name.back() == '"')
				name = name.substr(1, name.size() - 2);
			std::replace(name.begin(), name.end(), '\\', '/');
			return name;
		}

		// If it does not depend on the folder of the file that names it
		inline bool isAbsolute(const std::string &path)
		{
			return !path.empty() && (path[0] == '/' || (path.size() > 2 && path[1] == ':' && path[2] == '/'));
		}

		// After the first word of a line
		inline const char *afterToken(const std::string &line)
		{
			const char *text = line.c_str();
			while (isBlank(*text))
				text++;
			while (*text != 0 && !isBlank(*text))
				text++;
			return text;
		}
	}

	// Class: Loader
	//
	// Description: The OBJ Model Loader
	class Loader
	{
	public:
		// Default Constructor
		Loader()
		{

		}
		~Loader()
		{
			LoadedMeshes.clear();
		}

		// Load a file into the loader
		//
		// If file is loaded return true
		//
		// If the file is unable to be found
		// or unable to be loaded return false
		//
		// If its geometry is wrong, throw a LoadError
		bool LoadFile(std::string Path, bool triangulation = false)
		{
			// If the file is not an .obj file return false
			if (Path.size() < 4 || Path.substr(Path.size() - 4, 4) != ".obj")
				return false;


			std::ifstream file(Path);

			if (!file.is_open())
				return false;

			LoadedMeshes.clear();
			ignoredFaces = 0;

			std::vector<Vector3> Positions;
			std::vector<Vector2> TCoords;
			std::vector<Vector3> Normals;

			std::vector<Vertex> Vertices;
			std::vector<unsigned int> Indices;
			// Position in Vertices of each different vertex
			std::unordered_map<Vertex, unsigned int, VertexHash> VertexIndices;

			// Material of the faces that come next. It lasts until another one, also in other groups
			std::string matname;

			bool listening = false;
			std::string meshname;
			// Number for the next mesh of the group, if it uses several materials
			int meshNumber = 2;

			// Of each face. Here, so they do not ask for memory every time
			std::vector<unsigned int> iIndices;
			std::vector<Vertex> vVerts;

			Mesh tempMesh;

			#ifdef OBJL_CONSOLE_OUTPUT
			const unsigned short outputEveryNth = 1000;
			unsigned short outputIndicator = outputEveryNth;
			#endif

			std::string curline;
			// The current line, and how many have been read: a line can go on in the next ones
			size_t line = 0, read = 0;
			std::string more;
			auto fail = [&](const std::string &what) {
				throw LoadError(Path + ":" + std::to_string(line) + ": " + what + ": '" + curline + "'");
			};
			while (algorithm::readLine(file, curline))
			{
				line = ++read;
				const std::string token = algorithm::firstToken(curline);

				// Only where there are numbers: a comment or a name can end in a folder of Windows
				if (!curline.empty() && curline.back() == '\\' && (token == "v" || token == "vt" || token == "vn" || token == "f"))
				{
					while (!curline.empty() && curline.back() == '\\')
					{
						curline.back() = ' ';
						if (!algorithm::readLine(file, more))
							break;
						read++;
						curline += more;
					}
				}

				#ifdef OBJL_CONSOLE_OUTPUT
				if ((outputIndicator = ((outputIndicator + 1) % outputEveryNth)) == 1)
				{
					if (!meshname.empty())
					{
						std::cout
							<< "\r- " << meshname
							<< "\t| vertices > " << Positions.size()
							<< "\t| texcoords > " << TCoords.size()
							<< "\t| normals > " << Normals.size()
							<< "\t| triangles > " << (Vertices.size() / 3)
							<< (!matname.empty() ? "\t| material: " + matname : "");
					}
				}
				#endif

				// Generate a Mesh Object or Prepare for an object to be created
				if (token == "o" || token == "g" || curline[0] == 'g')
				{
					meshNumber = 2;
					if (!listening)
					{
						listening = true;

						if (token == "o" || token == "g")
						{
							meshname = algorithm::tail(curline);
						}
						else
						{
							meshname = "unnamed";
						}
					}
					else
					{
						// Generate the mesh to put into the array

						if (!Indices.empty() && !Vertices.empty())
						{
							// Create Mesh
							tempMesh = Mesh(Vertices, Indices);
							tempMesh.MeshName = meshname;
							tempMesh.MeshMaterial.name = matname;

							// Insert Mesh
							LoadedMeshes.push_back(tempMesh);

							// Cleanup
							Vertices.clear();
							VertexIndices.clear();
							Indices.clear();
							meshname.clear();

							meshname = algorithm::tail(curline);
						}
						else
						{
							if (token == "o" || token == "g")
							{
								meshname = algorithm::tail(curline);
							}
							else
							{
								meshname = "unnamed";
							}
						}
					}
					#ifdef OBJL_CONSOLE_OUTPUT
					std::cout << std::endl;
					outputIndicator = 0;
					#endif
				}
				// Generate a Vertex Position
				if (token == "v")
				{
					Vector3 vpos;
					const char *text = algorithm::afterToken(curline);
					if (!algorithm::readNumber(text, vpos.X) || !algorithm::readNumber(text, vpos.Y) || !algorithm::readNumber(text, vpos.Z))
						fail("un vertice necesita tres numeros");

					Positions.push_back(vpos);
				}
				// Generate a Vertex Texture Coordinate
				if (token == "vt")
				{
					Vector2 vtex;
					const char *text = algorithm::afterToken(curline);
					// The second one is optional
					if (!algorithm::readNumber(text, vtex.X) || (!algorithm::isEnd(text) && !algorithm::readNumber(text, vtex.Y)))
						fail("una coordenada de textura necesita uno o dos numeros");

					TCoords.push_back(vtex);
				}
				// Generate a Vertex Normal;
				if (token == "vn")
				{
					Vector3 vnor;
					const char *text = algorithm::afterToken(curline);
					if (!algorithm::readNumber(text, vnor.X) || !algorithm::readNumber(text, vnor.Y) || !algorithm::readNumber(text, vnor.Z))
						fail("una normal necesita tres numeros");

					Normals.push_back(vnor);
				}
				// Generate a Face (vertices & indices)
				if (token == "f")
				{
					iIndices.clear();
					vVerts.clear();

					// Generate the vertices
					if (!GenVerticesFromRawOBJ(vVerts, Positions, TCoords, Normals, curline))
						fail("la cara no se entiende o usa un vertice que no existe");

					// A point or a line
					if (vVerts.size() < 3)
					{
						ignoredFaces++;
						continue;
					}

					if (triangulation)
					{
						// Add Vertices
						for (int i = 0; i < int(vVerts.size()); i++)
						{
							Vertices.push_back(vVerts[i]);
						}

						VertexTriangluation(iIndices, vVerts);

						// Add Indices
						for (int i = 0; i < int(iIndices.size()); i++)
						{
							unsigned int indnum = (unsigned int)((Vertices.size()) - vVerts.size()) + iIndices[i];
							Indices.push_back(indnum);
						}
					} 
					else 
					{
						// Add Vertices
						for (int i = 0; i < int(vVerts.size()); i++) {
							// If it is already there, emplace returns the existing one
							auto it = VertexIndices.emplace(vVerts[i], (unsigned int)Vertices.size());
							if (it.second)
								Vertices.push_back(vVerts[i]);
							iIndices.push_back(it.first->second);
						}

						// A convex face is a fan of triangles from the first corner
						if (vVerts.size() <= 3 || !DivideConcaveFace(vVerts, iIndices, Indices))
						{
							for (int i = 2; i < int(iIndices.size()); i++) {
								Indices.push_back(iIndices[0]);
								Indices.push_back(iIndices[i - 1]);
								Indices.push_back(iIndices[i]);
							}
						}
					}
				}
				// Get Mesh Material Name
				if (token == "usemtl")
				{
					// Create new Mesh, if Material changes within a group
					if (!Indices.empty() && !Vertices.empty())
					{
						// Create Mesh
						tempMesh = Mesh(Vertices, Indices);
						// Name it after the group, with the first number that is free
						bool repeated;
						do {
							tempMesh.MeshName = meshname + "_" + std::to_string(meshNumber++);

							repeated = false;
							for (auto &m : LoadedMeshes)
								if (m.MeshName == tempMesh.MeshName)
									repeated = true;
						} while (repeated);
						tempMesh.MeshMaterial.name = matname;

						// Insert Mesh
						LoadedMeshes.push_back(tempMesh);

						// Cleanup
						Vertices.clear();
						VertexIndices.clear();
						Indices.clear();
					}
					matname = algorithm::tail(curline);

					#ifdef OBJL_CONSOLE_OUTPUT
					outputIndicator = 0;
					#endif
				}
				// Load Materials
				if (token == "mtllib")
				{
					// Generate LoadedMaterial

					const std::string library = algorithm::fileName(algorithm::tail(curline));

					// Generate a path to the material file
					std::vector<std::string> temp;
					algorithm::split(Path, temp, "/");

					pathToMaterial = "";

					if (temp.size() != 1 && !algorithm::isAbsolute(library))
					{
						for (int i = 0; i < temp.size() - 1; i++)
						{
							pathToMaterial += temp[i] + "/";
						}
					}


					pathToMaterial += library;

					#ifdef OBJL_CONSOLE_OUTPUT
					std::cout << std::endl << "- find materials in: " << pathToMaterial << std::endl;
					#endif

					// Load Materials
					LoadMaterials(pathToMaterial);
				}
			}

			#ifdef OBJL_CONSOLE_OUTPUT
			std::cout << std::endl;
			#endif

			// Deal with last mesh

			if (!Indices.empty() && !Vertices.empty())
			{
				// Create Mesh
				tempMesh = Mesh(Vertices, Indices);
				tempMesh.MeshName = meshname;
				tempMesh.MeshMaterial.name = matname;

				// Insert Mesh
				LoadedMeshes.push_back(tempMesh);
			}

			file.close();

			// Set Materials for each Mesh. If it is not in the file of materials, it only keeps the name
			for (auto &m : LoadedMeshes)
			{
				for (auto &material : LoadedMaterials)
				{
					if (material.name == m.MeshMaterial.name)
					{
						m.MeshMaterial = material;
						break;
					}
				}
			}

			if (LoadedMeshes.empty())
			{
				return false;
			}
			else
			{
				return true;
			}
		}

		// Load Materials from .mtl file
		bool LoadMaterials(std::string path)
		{
			// If the file is not a material file return false
			if (path.size() < 4 || path.substr(path.size() - 4, path.size()) != ".mtl")
				return false;

			std::ifstream file(path);

			// If the file is not found return false
			if (!file.is_open())
				return false;

			Material tempMaterial;

			bool listening = false;

			// Go through each line looking for material variables
			std::string curline;
			size_t line = 0;
			// Without one of its values, a material can be used: it keeps the default one
			auto warn = [&]() {
				warnings.push_back(path + ":" + std::to_string(line) + ": no se entiende '" + curline + "'");
			};
			auto readTexture = [&](std::string &name) {
				bool changes;
				name = ReadTexture(curline, changes);
				if (name.empty())
					warn();
				else if (changes)
					warnings.push_back(path + ":" + std::to_string(line) + ": se ignoran las opciones de la textura '" + name + "'");
			};
			while (algorithm::readLine(file, curline))
			{
				line++;
				// new material and material name
				if (algorithm::firstToken(curline) == "newmtl")
				{
					if (!listening)
					{
						listening = true;

						if (curline.size() > 7)
						{
							tempMaterial.name = algorithm::tail(curline);
						}
						else
						{
							tempMaterial.name = "none";
						}
					}
					else
					{
						// Generate the material

						// Push Back loaded Material
						LoadedMaterials.push_back(tempMaterial);

						// Clear Loaded Material
						tempMaterial = Material();

						if (curline.size() > 7)
						{
							tempMaterial.name = algorithm::tail(curline);
						}
						else
						{
							tempMaterial.name = "none";
						}
					}
				}
				// Ambient Color
				if (algorithm::firstToken(curline) == "Ka")
				{
					if (!ReadColor(curline, tempMaterial.Ka))
						warn();
				}
				// Diffuse Color
				if (algorithm::firstToken(curline) == "Kd")
				{
					if (!ReadColor(curline, tempMaterial.Kd))
						warn();
				}
				// Specular Color
				if (algorithm::firstToken(curline) == "Ks")
				{
					if (!ReadColor(curline, tempMaterial.Ks))
						warn();
				}
				// Specular Exponent
				if (algorithm::firstToken(curline) == "Ns")
				{
					const char *text = algorithm::afterToken(curline);
					if (!algorithm::readNumber(text, tempMaterial.Ns))
						warn();
				}
				// Optical Density
				if (algorithm::firstToken(curline) == "Ni")
				{
					const char *text = algorithm::afterToken(curline);
					if (!algorithm::readNumber(text, tempMaterial.Ni))
						warn();
				}
				// Dissolve
				if (algorithm::firstToken(curline) == "d")
				{
					// With -halo, the opacity depends on the angle: it is used in the whole face
					std::string value = algorithm::tail(curline);
					if (algorithm::firstToken(value) == "-halo")
						value = algorithm::tail(value);
					const char *text = value.c_str();
					if (!algorithm::readNumber(text, tempMaterial.d))
						warn();
				}
				// Illumination
				if (algorithm::firstToken(curline) == "illum")
				{
					const char *text = algorithm::afterToken(curline);
					float illum;
					if (algorithm::readNumber(text, illum) && illum >= 0 && illum <= 10)
						tempMaterial.illum = int(illum);
					else
						warn();
				}
				// Ambient Texture Map
				if (algorithm::firstToken(curline) == "map_Ka")
				{
					readTexture(tempMaterial.map_Ka);
				}
				// Diffuse Texture Map
				if (algorithm::firstToken(curline) == "map_Kd")
				{
					readTexture(tempMaterial.map_Kd);
				}
				// Specular Texture Map
				if (algorithm::firstToken(curline) == "map_Ks")
				{
					readTexture(tempMaterial.map_Ks);
				}
				// Specular Hightlight Map
				if (algorithm::firstToken(curline) == "map_Ns")
				{
					readTexture(tempMaterial.map_Ns);
				}
				// Alpha Texture Map
				if (algorithm::firstToken(curline) == "map_d")
				{
					readTexture(tempMaterial.map_d);
				}
				// Bump Map
				if (algorithm::firstToken(curline) == "map_Bump" || algorithm::firstToken(curline) == "map_bump" || algorithm::firstToken(curline) == "bump")
				{
					readTexture(tempMaterial.map_bump);
				}
			}

			// Deal with last material

			// Push Back loaded Material
			LoadedMaterials.push_back(tempMaterial);

			// Test to see if anything was loaded
			// If not return false
			if (LoadedMaterials.empty())
				return false;
			// If so return true
			else
				return true;
		}

		// Loaded Mesh Objects
		std::vector<Mesh> LoadedMeshes;
		// Loaded Material Objects
		std::vector<Material> LoadedMaterials;
		// Material path
		std::string pathToMaterial;
		// Faces of the last file with less than three corners
		size_t ignoredFaces = 0;
		// Lines of the materials that have not been understood
		std::vector<std::string> warnings;

	private:
		// The name of the image of a texture, without the options before it. They are not supported: changes says
		// whether some of them should be seen
		static std::string ReadTexture(const std::string &curline, bool &changes)
		{
			// Values of each option. The ones with -1 have from one to three numbers
			static const struct { const char *name; int values; bool changes; } options[] = {
				{"-blendu", 1, false}, {"-blendv", 1, false}, {"-clamp", 1, false}, {"-texres", 1, false}, {"-bm", 1, false}, {"-boost", 1, false},
				{"-cc", 1, true}, {"-imfchan", 1, true}, {"-mm", 2, true}, {"-o", -1, true}, {"-s", -1, true}, {"-t", -1, true}
			};
			changes = false;
			std::string rest = algorithm::tail(curline);
			for (bool found = true; found && !rest.empty() && rest[0] == '-';)
			{
				found = false;
				const std::string word = algorithm::firstToken(rest);
				for (auto &option : options)
				{
					if (word != option.name)
						continue;
					found = true;
					changes |= option.changes;
					rest = algorithm::tail(rest);
					for (int i = 0; i < option.values; i++)
						rest = algorithm::tail(rest);
					for (int i = 0; i < 3 && option.values < 0; i++)
					{
						const char *text = rest.c_str();
						float number;
						if (!algorithm::readNumber(text, number))
							break;
						rest = algorithm::tail(rest);
					}
					break;
				}
			}
			return algorithm::fileName(rest);
		}

		// Three numbers, or one for the three. The ones with a name (spectral, xyz) are not supported
		static bool ReadColor(const std::string &curline, Vector3 &color)
		{
			const char *text = algorithm::afterToken(curline);
			Vector3 value;
			if (!algorithm::readNumber(text, value.X))
				return false;
			if (algorithm::isEnd(text))
				value.Y = value.Z = value.X;
			else if (!algorithm::readNumber(text, value.Y) || !algorithm::readNumber(text, value.Z))
				return false;
			color = value;
			return true;
		}

		// Generate vertices from a list of positions, 
		//	tcoords, normals and a face line: v, v/vt, v//vn or v/vt/vn for each corner.
		//	If some of them does not exist, return false
		bool GenVerticesFromRawOBJ(std::vector<Vertex>& oVerts,
			const std::vector<Vector3>& iPositions,
			const std::vector<Vector2>& iTCoords,
			const std::vector<Vector3>& iNormals,
			const std::string& icurline)
		{
			bool noNormal = false;

			const char *text = algorithm::afterToken(icurline);
			while (!algorithm::isEnd(text))
			{
				Vertex vVert;
				long index = algorithm::readIndex(text, iPositions.size());
				if (index < 0)
					return false;
				vVert.Position = iPositions[index];

				if (*text == '/' && *++text != '/' && *text != 0 && !algorithm::isBlank(*text))
				{
					index = algorithm::readIndex(text, iTCoords.size());
					if (index < 0)
						return false;
					vVert.TextureCoordinate = iTCoords[index];
				}

				if (*text == '/' && *++text != 0 && !algorithm::isBlank(*text))
				{
					index = algorithm::readIndex(text, iNormals.size());
					if (index < 0)
						return false;
					vVert.Normal = iNormals[index];
				}
				else
				{
					noNormal = true;
				}

				if (*text != 0 && !algorithm::isBlank(*text))
					return false;
				oVerts.push_back(vVert);
			}

			// take care of missing normals
			// these may not be truly acurate but it is the 
			// best they get for not compiling a mesh with normals	
			if (noNormal && oVerts.size() >= 3)
			{
				double n[3];
				FaceNormal(oVerts, n);
				const double length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
				const Vector3 normal = length > 0 ? Vector3(n[0] / length, n[1] / length, n[2] / length) : Vector3();

				for (int i = 0; i < int(oVerts.size()); i++)
				{
					oVerts[i].Normal = normal;
				}
			}
			return true;
		}

		// Normal of the whole face, with Newell's method: it does not depend on which corner is the first.
		// It looks at whoever sees them counterclockwise, and its length is twice the area
		static void FaceNormal(const std::vector<Vertex>& corners, double n[3])
		{
			n[0] = n[1] = n[2] = 0;
			const Vector3& o = corners[0].Position;
			for (size_t i = 1; i + 1 < corners.size(); i++)
			{
				const Vector3 &p = corners[i].Position, &q = corners[i + 1].Position;
				const double u[] = {(double)p.X - o.X, (double)p.Y - o.Y, (double)p.Z - o.Z};
				const double v[] = {(double)q.X - o.X, (double)q.Y - o.Y, (double)q.Z - o.Z};
				n[0] += u[1] * v[2] - u[2] * v[1];
				n[1] += u[2] * v[0] - u[0] * v[2];
				n[2] += u[0] * v[1] - u[1] * v[0];
			}
		}

		// Twice the area of the triangle a, b, c seen from the normal n, multiplied by the length of n.
		// It is negative if they turn the other way
		static double Turn(const Vector3& a, const Vector3& b, const Vector3& c, const double n[3])
		{
			const double u[] = {(double)b.X - a.X, (double)b.Y - a.Y, (double)b.Z - a.Z};
			const double v[] = {(double)c.X - a.X, (double)c.Y - a.Y, (double)c.Z - a.Z};
			return (u[1] * v[2] - u[2] * v[1]) * n[0] + (u[2] * v[0] - u[0] * v[2]) * n[1] + (u[0] * v[1] - u[1] * v[0]) * n[2];
		}

		// Divide a concave face into triangles, cutting its ears one by one: the convex corners whose
		// triangle has no other corner inside. If the face is convex, or if it cannot be divided because
		// it crosses itself, return false without adding anything
		static bool DivideConcaveFace(const std::vector<Vertex>& corners,
			const std::vector<unsigned int>& indices,
			std::vector<unsigned int>& oIndices)
		{
			const size_t amount = corners.size();

			double n[3];
			FaceNormal(corners, n);
			const double margin = 1e-6 * (n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);

			bool concave = false;
			for (size_t i = 0; i < amount && !concave; i++)
				concave = Turn(corners[i].Position, corners[(i + 1) % amount].Position, corners[(i + 2) % amount].Position, n) < -margin;
			if (!concave)
				return false;

			std::vector<size_t> left;
			for (size_t i = 0; i < amount; i++)
				left.push_back(i);
			std::vector<unsigned int> triangles;
			while (left.size() >= 3)
			{
				bool cut = false;
				for (size_t i = 0; i < left.size() && !cut; i++)
				{
					const size_t previous = left[(i + left.size() - 1) % left.size()], next = left[(i + 1) % left.size()];
					const Vector3 &a = corners[previous].Position, &b = corners[left[i]].Position, &c = corners[next].Position;
					if (Turn(a, b, c, n) <= margin)
						continue;

					cut = true;
					for (size_t k = 0; k < left.size() && cut; k++)
					{
						const Vector3& p = corners[left[k]].Position;
						// Also the ones in another corner with the same position, as in a face with a hole
						if (p == a || p == b || p == c)
							continue;
						cut = Turn(a, b, p, n) < 0 || Turn(b, c, p, n) < 0 || Turn(c, a, p, n) < 0;
					}
					if (!cut)
						continue;
					triangles.push_back(indices[previous]);
					triangles.push_back(indices[left[i]]);
					triangles.push_back(indices[next]);
					left.erase(left.begin() + i);
				}
				// Without ears, a corner in the middle of a straight side has no triangle of its own
				for (size_t i = 0; i < left.size() && !cut; i++)
				{
					const Vector3 &a = corners[left[(i + left.size() - 1) % left.size()]].Position, &c = corners[left[(i + 1) % left.size()]].Position;
					if (std::abs(Turn(a, corners[left[i]].Position, c, n)) > margin)
						continue;
					left.erase(left.begin() + i);
					cut = true;
				}
				if (!cut)
					return false;
			}
			oIndices.insert(oIndices.end(), triangles.begin(), triangles.end());
			return true;
		}

		// Triangulate a list of vertices into a face by printing
		//	inducies corresponding with triangles within it
		void VertexTriangluation(std::vector<unsigned int>& oIndices,
			const std::vector<Vertex>& iVerts)
		{
			// If there are 2 or less verts,
			// no triangle can be created,
			// so exit
			if (iVerts.size() < 3)
			{
				return;
			}
			// If it is a triangle no need to calculate it
			if (iVerts.size() == 3)
			{
				oIndices.push_back(0);
				oIndices.push_back(1);
				oIndices.push_back(2);
				return;
			}

			// Create a list of vertices
			std::vector<Vertex> tVerts = iVerts;

			int prevVertsNum = 0;

			while (true)
			{
				// For every vertex
				for (int i = 0; i < int(tVerts.size()); i++)
				{
					// pPrev = the previous vertex in the list
					Vertex pPrev;
					if (i == 0)
					{
						pPrev = tVerts[tVerts.size() - 1];
					}
					else
					{
						pPrev = tVerts[i - 1];
					}

					// pCur = the current vertex;
					Vertex pCur = tVerts[i];

					// pNext = the next vertex in the list
					Vertex pNext;
					if (i == tVerts.size() - 1)
					{
						pNext = tVerts[0];
					}
					else
					{
						pNext = tVerts[i + 1];
					}

					// Check to see if there are only 3 verts left
					// if so this is the last triangle
					if (tVerts.size() == 3)
					{
						// Create a triangle from pCur, pPrev, pNext
						for (int j = 0; j < int(tVerts.size()); j++)
						{
							if (iVerts[j].Position == pCur.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == pPrev.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == pNext.Position)
								oIndices.push_back(j);
						}

						tVerts.clear();
						break;
					}
					if (tVerts.size() == 4)
					{
						// Create a triangle from pCur, pPrev, pNext
						for (int j = 0; j < int(iVerts.size()); j++)
						{
							if (iVerts[j].Position == pCur.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == pPrev.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == pNext.Position)
								oIndices.push_back(j);
						}

						Vector3 tempVec;
						for (int j = 0; j < int(tVerts.size()); j++)
						{
							if (tVerts[j].Position != pCur.Position
								&& tVerts[j].Position != pPrev.Position
								&& tVerts[j].Position != pNext.Position)
							{
								tempVec = tVerts[j].Position;
								break;
							}
						}

						// Create a triangle from pCur, pPrev, pNext
						for (int j = 0; j < int(iVerts.size()); j++)
						{
							if (iVerts[j].Position == pPrev.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == pNext.Position)
								oIndices.push_back(j);
							if (iVerts[j].Position == tempVec)
								oIndices.push_back(j);
						}

						tVerts.clear();
						break;
					}

					// If Vertex is not an interior vertex
					float angle = math::AngleBetweenV3(pPrev.Position - pCur.Position, pNext.Position - pCur.Position) * (180 / 3.14159265359);
					if (angle <= 0 && angle >= 180)
						continue;

					// If any vertices are within this triangle
					bool inTri = false;
					for (int j = 0; j < int(iVerts.size()); j++)
					{
						if (algorithm::inTriangle(iVerts[j].Position, pPrev.Position, pCur.Position, pNext.Position)
							&& iVerts[j].Position != pPrev.Position
							&& iVerts[j].Position != pCur.Position
							&& iVerts[j].Position != pNext.Position)
						{
							inTri = true;
							break;
						}
					}
					if (inTri)
						continue;

					// Create a triangle from pCur, pPrev, pNext
					for (int j = 0; j < int(iVerts.size()); j++)
					{
						if (iVerts[j].Position == pCur.Position)
							oIndices.push_back(j);
						if (iVerts[j].Position == pPrev.Position)
							oIndices.push_back(j);
						if (iVerts[j].Position == pNext.Position)
							oIndices.push_back(j);
					}

					// Delete pCur from the list
					for (int j = 0; j < int(tVerts.size()); j++)
					{
						if (tVerts[j].Position == pCur.Position)
						{
							tVerts.erase(tVerts.begin() + j);
							break;
						}
					}

					// reset i to the start
					// -1 since loop will add 1 to it
					i = -1;
				}

				// if no triangles were created
				if (oIndices.size() == 0)
					break;

				// if no more vertices
				if (tVerts.size() == 0 || tVerts.size() == prevVertsNum)
					break;

				prevVertsNum = tVerts.size();
			}
		}
	};
}
