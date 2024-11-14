#pragma once

#include <cstdint>

struct FramebufferSpecification {
	uint32_t Width, Height;

	bool SwapChainTarget = false;  // Render to screen
};

/**
 * @class Framebuffer
 * @brief A class representing a framebuffer object.
 * 
 * The Framebuffer class encapsulates the creation, binding, and management
 * of a framebuffer. It provides methods to bind and unbind the framebuffer,
 * retrieve its specification, get the color attachment, resize the framebuffer,
 * and invalidate (recreate) it based on its specification.
 * 
 * @note The framebuffer is an essential component in graphics programming,
 * used for off-screen rendering and various rendering techniques.
 * 
 * @see FramebufferSpecification
 */
class Framebuffer {
public:
	Framebuffer(const FramebufferSpecification& spec);
	~Framebuffer();

	void Bind() const;
	void Unbind() const;


	/**
	 * @brief Retrieves the specification of the framebuffer.
	 * 
	 * @return const FramebufferSpecification& A constant reference to the framebuffer specification.
	 */
	const FramebufferSpecification& GetSpecification() const { return m_Specification; }

	uint32_t GetColourAttachment() const { return m_ColourAttachment; }

	void Resize(uint32_t width, uint32_t height);

	void Invalidate();  // Recreate framebuffer from specification
private:
	/**
	 * @brief Holds the specification details for the framebuffer.
	 * 
	 * This structure contains various parameters and settings that define
	 * the properties and behavior of a framebuffer. It is used to configure
	 * and initialize framebuffer objects.
	 */
	FramebufferSpecification m_Specification;

	uint32_t m_RendererID = 0;
	uint32_t m_ColourAttachment = 0;
	uint32_t m_DepthAttachment = 0;
};
