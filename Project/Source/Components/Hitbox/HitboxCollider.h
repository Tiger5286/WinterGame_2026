#pragma once

class HitboxCollider
{
public:
	static constexpr unsigned int kColor = 0xffff00;
	static constexpr unsigned int kWeakPointColor = 0xff0000;

	enum class Type
	{
		Sphere,
		Capsule
	};

public:
	HitboxCollider();
	virtual ~HitboxCollider();

	virtual void Update() = 0;
	virtual void Draw() = 0;

	virtual const Type GetType() const = 0;

	void SetEnable(bool isEnable) { m_isEnabled = isEnable; }
	bool IsEnabled() const { return m_isEnabled; }

protected:
	bool m_isEnabled = true;
};