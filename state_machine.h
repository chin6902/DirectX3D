/*============================================================================
Contents   :  [state_machine.h]
              
Author     : Chin Qing You
LastUpdate : 2026/12/04
-----------------------------------------------------------------------------

============================================================================*/
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <memory>

template <class Owner>
class State
{
public:
	virtual ~State() = default;

	virtual void Enter(Owner& /*owner*/) {}
	virtual void Update(Owner& owner, float delta_time) = 0;
	virtual void Exit(Owner& /*owner*/) {}

	virtual const char* GetName() const = 0;	
};

template <class Owner>
class StateMachine
{
public:
	explicit StateMachine(Owner& owner) : m_Owner(owner) {}

	void ChangeState(std::unique_ptr<State<Owner>> next)
	{
		m_Next = std::move(next);
	}

	void Update(float delta_time)
	{
		ApplyChange();
		if (m_Current)
		{
			m_Current->Update(m_Owner, delta_time);
		}
	}

	const char* GetStateName() const
	{
		return m_Current ? m_Current->GetName() : "-";
	}

private:
	void ApplyChange()
	{
		if (!m_Next)
		{
			return;
		}
		if (m_Current)
		{
			m_Current->Exit(m_Owner);
		}
		m_Current = std::move(m_Next);   
		m_Current->Enter(m_Owner);
	}

	Owner& m_Owner;
	std::unique_ptr<State<Owner>> m_Current;
	std::unique_ptr<State<Owner>> m_Next;
};

#endif
